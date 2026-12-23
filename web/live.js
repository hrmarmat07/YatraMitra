// Live trip: starts from the user's position and re-plans as the day goes on.
(() => {
  const KEY = "yatramitra-live";
  const ARRIVE_KM = 0.15, LEAVE_KM = 0.35, LATE_MIN = 15;
  let trip = null, pos = null, watch = null, busy = false;

  const box = document.createElement("div");
  box.className = "panel top-gap";
  document.getElementById("p3").insertBefore(box, document.getElementById("loading"));

  const save = () => { try { trip ? localStorage.setItem(KEY, JSON.stringify(trip)) : localStorage.removeItem(KEY); } catch (e) {} };
  const km = (a, b) => {
    const r = Math.PI / 180;
    const h = Math.sin((b.lat - a.lat) * r / 2) ** 2 + Math.cos(a.lat * r) * Math.cos(b.lat * r) * Math.sin((b.lon - a.lon) * r / 2) ** 2;
    return 12742 * Math.asin(Math.sqrt(h));
  };
  const el = (tag, text, cls) => { const e = document.createElement(tag); e.textContent = text; if (cls) e.className = cls; return e; };
  const button = (text, fn) => { const b = el("button", text, "btn"); b.type = "button"; b.onclick = fn; return b; };
  const mapsUrl = (to, mode) => {
    const travel = /walk/i.test(mode) ? "walking" : /metro|bus|train/i.test(mode) ? "transit" : "driving";
    const from = pos ? `&origin=${pos.lat},${pos.lon}` : "";
    return `https://www.google.com/maps/dir/?api=1${from}&destination=${to.lat},${to.lon}&travelmode=${travel}`;
  };

  function draw(message) {
    box.replaceChildren(el("h3", "Live trip"));
    if (message) box.append(el("p", message, "note"));
    if (!trip) {
      box.append(el("p", "Start from where you are now. Keep this page open so the plan can follow you.", "mut"), button("Start live trip", start));
      return;
    }
    const left = Math.max(0, Math.round((trip.deadline - Date.now()) / 60000));
    box.append(el("p", `Time left: ${left} min · Budget left (estimate): ₹${Math.round(trip.budget)}`, "mut"));
    const next = trip.visiting || trip.next;
    if (next) {
      box.append(el("h3", (trip.visiting ? "You are at " : "Next: ") + next.name));
      if (!trip.visiting) {
        trip.legs.forEach(l => box.append(el("p", `${l.title} (${l.detail})`, "mut")));
        const a = el("a", "Directions in Google Maps", "btn gmaps-btn");
        a.href = mapsUrl(next, trip.mode); a.target = "_blank"; a.rel = "noopener";
        box.append(a);
      }
      const row = el("div", "", "btns");
      row.append(trip.visiting ? button("Done here", done) : button("I have reached", arrive), button("Skip this place", skip));
      box.append(row);
    }
    if (trip.later.length) box.append(el("p", (trip.visiting ? "After this: " : "Then: ") + trip.later.join(" → "), "mut"));
    const row = el("div", "", "btns");
    row.append(button("Re-plan now", () => replan()), button("End live trip", end));
    box.append(row);
  }

  async function replan(message) {
    if (!trip || !pos || busy) return;
    busy = true;
    try {
      const now = new Date();
      const hours = (trip.deadline - now) / 3600000;
      // while visiting, keep the current place out and leave time to finish it
      const ids = trip.pending.filter(id => !trip.visiting || id !== trip.visiting.id);
      const from = trip.visiting || pos;
      let j = null;
      if (hours >= 0.1 && ids.length) {
        const body = new URLSearchParams({ ...trip.query, places: ids.join(","), hours, budget: Math.max(0, Math.floor(trip.budget)),
          lat: from.lat, lon: from.lon, start: now.getHours() * 60 + now.getMinutes() });
        j = await api("/api/plan", { method: "POST", body });
      }
      const stops = j && !j.empty ? j.route.slice(1) : [];
      const names = stops.map(s => s.name);
      if (trip.visiting) {
        trip.later = names;
      } else {
        const first = stops[0];
        trip.next = first ? { ...first, id: trip.places.find(p => p.name === first.name).id } : null;
        const end = first ? j.rows.findIndex(r => !r.travel && r.title === "Visit " + first.name) : 0;
        trip.legs = first ? j.rows.slice(0, end).filter(r => r.travel) : [];
        trip.mode = trip.legs.length ? trip.legs[0].mode : "";
        trip.later = names.slice(1);
      }
      save();
      draw(message || (!trip.next && !trip.visiting ? "No more places fit in the time and budget left." : ""));
    } catch (e) { draw(e.message); } finally { busy = false; }
  }

  function arrive() {
    if (!trip || !trip.next || busy) return;
    const travelCost = trip.legs.reduce((s, l) => s + Number((l.detail.match(/Rs (\d+)/) || [0, 0])[1]), 0);
    const info = trip.places.find(p => p.id === trip.next.id);
    trip.budget -= travelCost + info.ticket;
    trip.visiting = { ...trip.next, visit: info.visit, since: Date.now(), warned: false };
    trip.next = null;
    replan();
  }

  function done() {
    if (!trip || !trip.visiting || busy) return;
    trip.pending = trip.pending.filter(id => id !== trip.visiting.id);
    trip.visiting = null;
    replan("Plan updated for the time you have left.");
  }

  function skip() {
    const cur = trip && (trip.visiting || trip.next);
    if (!cur || busy) return;
    trip.pending = trip.pending.filter(id => id !== cur.id);
    trip.visiting = trip.next = null;
    replan("Skipped " + cur.name + ".");
  }

  function onPosition(p) {
    pos = { lat: p.coords.latitude, lon: p.coords.longitude };
    if (!trip || busy || p.coords.accuracy > 100) return;
    if (trip.next && km(pos, trip.next) < ARRIVE_KM) arrive();
    else if (trip.visiting && km(pos, trip.visiting) > LEAVE_KM) done();
  }

  function follow(then) {
    if (!navigator.geolocation) return draw("This browser cannot give your location.");
    let first = true;
    watch = navigator.geolocation.watchPosition(p => {
      onPosition(p);
      if (first) { first = false; then(); }
    }, () => draw("Location is not available. Allow location permission and try again."), { enableHighAccuracy: true, maximumAge: 10000, timeout: 20000 });
  }

  function start() {
    const query = Object.fromEntries(new URL(shareUrl()).searchParams);
    if (!query.places) return draw("Choose places first.");
    draw("Finding your location…");
    follow(async () => {
      try {
        const j = await api(`/api/places?country=${encodeURIComponent(query.country)}&city=${encodeURIComponent(query.city)}`);
        trip = { query, places: j.places, pending: query.places.split(",").map(Number), budget: Number(query.budget),
          deadline: Date.now() + Number(query.hours) * 3600000, next: null, visiting: null, legs: [], later: [], mode: "" };
        await replan();
        if (trip && !trip.next) end("No plan fits from where you are. Try more time or budget.");
      } catch (e) { draw(e.message); }
    });
  }

  function end(message) {
    if (watch !== null) navigator.geolocation.clearWatch(watch);
    watch = null; trip = null; save();
    draw(typeof message === "string" ? message : "");
  }

  // when the user stays longer than planned, refresh the rest of the day
  setInterval(() => {
    const v = trip && trip.visiting;
    if (v && !v.warned && (Date.now() - v.since) / 60000 > v.visit + LATE_MIN) {
      v.warned = true;
      replan("You are staying longer than planned, so the later places were updated.");
    }
  }, 60000);

  draw();
  try {
    const old = JSON.parse(localStorage.getItem(KEY));
    if (old && old.deadline > Date.now()) {
      trip = old;
      show(3);
      draw("Your live trip was restored.");
      follow(() => replan());
    }
  } catch (e) {}
})();
