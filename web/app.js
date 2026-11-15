const $ = id => document.getElementById(id);
const VIBES = ["History", "Photo spots", "Spiritual", "Food", "Chill"];
const VICON = ["\u{1F3DB}\uFE0F", "\u{1F4F8}", "\u{1F6D5}", "\u{1F35C}", "\u{1F33F}"];
const MODES = [["Fastest", "Saves minutes", "\u26A1"], ["Cheapest", "Saves rupees", "\u{1F4B8}"], ["Balanced", "Best of both", "\u2696\uFE0F"]];
const MICON = { Walk: "\u{1F6B6}", Auto: "\u{1F6FA}", Cab: "\u{1F695}", Metro: "\u{1F687}" };
const SUN = '<circle cx="258" cy="42" r="20" fill="#FFF6D6" opacity=".9"/>';
// a drawn scene for each main vibe, used when a place has no photo
const SCENE = [
  SUN + '<path fill="#B5543A" d="M60 70h200v70H60zM60 70V58h16v12M92 70V58h16v12M124 70V58h16v12M156 70V58h16v12M188 70V58h16v12M220 70V58h16v12M244 70V58h16v12"/><path fill="#7A2E1E" d="M140 140v-30q20-26 40 0v30z"/><rect y="140" width="320" height="20" fill="#E0A96D"/>',
  SUN + '<rect x="92" y="32" width="136" height="14" fill="#B58B66"/><rect x="100" y="46" width="120" height="94" fill="#C9A27E"/><path fill="url(#g1)" d="M140 140v-50q20-30 40 0v50z"/><rect y="140" width="320" height="20" fill="#7BC47F"/>',
  SUN + '<path fill="#F3E9FF" d="M50 140v-24q20-30 40 0v24zM230 140v-24q20-30 40 0v24z"/><path fill="#fff" d="M90 140V100q70-100 140 0v40z"/><path stroke="#E0A800" stroke-width="3" d="M160 40V20"/><rect y="140" width="320" height="20" fill="#9E87D8"/>',
  SUN + '<path fill="#D9482B" d="M100 90h120a60 50 0 0 1-120 0z"/><path fill="none" stroke="#fff" stroke-width="4" stroke-linecap="round" d="M130 74q-8-12 0-22M160 70q-8-12 0-22M190 74q-8-12 0-22"/><rect y="140" width="320" height="20" fill="#B5643C"/>',
  SUN + '<rect y="120" width="320" height="40" fill="#4FB6B0"/><path fill="#FF9EBB" d="M160 124c-30-4-40-30-30-46 16 8 26 24 30 46 4-22 14-38 30-46 10 16 0 42-30 46z"/><path fill="#FFB6CB" d="M160 124c-12-18-12-40 0-62 12 22 12 44 0 62z"/>'
];
// ===== Data the page remembers =====
const state = { cities: [], places: [], picked: new Set(), vibes: new Set(), mode: 2, text: "" };

const esc = s => String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const rs = s => String(s).replace(/Rs (\d)/g, "\u20B9$1");
const money = n => "\u20B9" + Math.round(n).toLocaleString("en-IN");

// ===== Helpers: show errors, switch screens, talk to the server =====
function showError(msg) {
  ["err", "err2"].forEach(id => { $(id).textContent = msg; $(id).hidden = !msg; });
}

function show(n) {
  $("p1").hidden = n !== 1;
  $("rest").hidden = n === 1;
  $("p2").hidden = n !== 2;
  $("p3").hidden = n !== 3;
  for (let i = 1; i <= 3; i++) $("s" + i).className = "st" + (i === n ? " on" : i < n ? " done" : "");
  showError("");
  window.scrollTo(0, 0);
}

async function api(path, options) {
  let r;
  try { r = await fetch(path, options); } catch (e) { throw new Error("Cannot reach the server. Is ./server still running?"); }
  const j = await r.json();
  if (!j.ok) throw new Error(j.error || "Something went wrong");
  return j;
}

const fillSelect = (el, values) => { el.innerHTML = values.map(v => `<option>${esc(v)}</option>`).join(""); };
const fillCities = () => fillSelect($("city"), state.cities.filter(x => x.country === $("country").value).map(x => x.city));

// ===== Step 1: choose the city and the places =====
async function loadPlaces() {
  try {
    const j = await api(`/api/places?country=${encodeURIComponent($("country").value)}&city=${encodeURIComponent($("city").value)}`);
    state.places = j.places;
    state.picked.clear();
    $("startnote").textContent = "You start at " + state.places[0].name + ". Tick the places you want to see.";
    renderPlaces();
  } catch (e) { showError(e.message); }
}

function renderPlaces() {
  $("grid").innerHTML = state.places.slice(1).map(p => {
    const main = p.vibes.indexOf(Math.max(...p.vibes));
    const tags = p.vibes.map((v, i) => [v, i]).sort((a, b) => b[0] - a[0]).slice(0, 2)
      .map(x => `<span class="tag">${VICON[x[1]]} ${VIBES[x[1]]}</span>`).join("");
    const on = state.picked.has(p.id);
    return `<label class="card${on ? " on" : ""}">
      <input class="vh" type="checkbox" data-id="${p.id}" ${on ? "checked" : ""}>
      <div class="media"><svg viewBox="0 0 320 160" preserveAspectRatio="xMidYMid slice" aria-hidden="true"><rect width="320" height="160" fill="url(#g${main})"/>${SCENE[main]}</svg>
      <img src="img/${encodeURIComponent(p.key)}.jpg" alt="" loading="lazy"><span class="badge" aria-hidden="true">${on ? "&#10003;" : "+"}</span></div>
      <div class="body"><h3>${esc(p.name)}</h3><div class="tags">${tags}</div><div class="time">About ${p.visit} min here</div></div></label>`;
  }).join("");
  document.querySelectorAll("#grid img").forEach(im => im.addEventListener("error", () => im.remove()));
  document.querySelectorAll("#grid input").forEach(box => box.addEventListener("change", () => {
    const id = Number(box.dataset.id), card = box.closest(".card");
    if (box.checked) state.picked.add(id); else state.picked.delete(id);
    card.classList.toggle("on", box.checked);
    card.querySelector(".badge").innerHTML = box.checked ? "&#10003;" : "+";
    updateCount();
  }));
  updateCount();
}

function updateCount() {
  const n = state.picked.size;
  $("count").textContent = n + (n === 1 ? " place selected" : " places selected");
  $("next1").disabled = n === 0 || n > 15;
  showError(n > 15 ? "Choose at most 15 places" : "");
}

// ===== Step 2: limits (time, budget, priority, vibes) =====
function buildOptions() {
  $("modes").innerHTML = MODES.map((m, i) => `<label class="opt${i === state.mode ? " on" : ""}"><input class="vh" type="radio" name="mode" value="${i}" ${i === state.mode ? "checked" : ""}><b>${m[2]} ${m[0]}</b><small>${m[1]}</small></label>`).join("");
  $("vibes").innerHTML = VIBES.map((v, i) => `<label class="opt${state.vibes.has(i) ? " on" : ""}"><input class="vh" type="checkbox" value="${i}" ${state.vibes.has(i) ? "checked" : ""}>${VICON[i]} ${v}</label>`).join("");
  $("chips").innerHTML = [500, 1000, 2000, 5000].map(v => `<button type="button" class="chip" data-v="${v}">${money(v)}</button>`).join("");
  document.querySelectorAll("#modes input").forEach(r => r.addEventListener("change", () => { state.mode = Number(r.value); buildOptions(); }));
  document.querySelectorAll("#vibes input").forEach(c => c.addEventListener("change", () => {
    if (c.checked) state.vibes.add(Number(c.value)); else state.vibes.delete(Number(c.value));
    c.closest(".opt").classList.toggle("on", c.checked);
  }));
  document.querySelectorAll(".chip").forEach(c => c.addEventListener("click", () => { $("budget").value = c.dataset.v; summary(); }));
}

function summary() {
  const h = Number($("hours").value);
  $("hoursText").textContent = h + (h === 1 ? " hour" : " hours");
  $("sumCity").textContent = $("city").value + ", " + $("country").value;
  $("sumPlaces").textContent = state.picked.size + " selected";
  $("sumTime").textContent = $("hoursText").textContent;
  $("sumBudget").textContent = money(Number($("budget").value) || 0);
}

// ===== Step 3: show the plan (map, timeline, totals) =====
function drawMap(route) {
  const la = route.map(p => p.lat), lo = route.map(p => p.lon);
  const minLa = Math.min(...la), maxLa = Math.max(...la), minLo = Math.min(...lo), maxLo = Math.max(...lo);
  const pts = route.map(p => [60 + (p.lon - minLo) / (maxLo - minLo + 1e-9) * 340, 270 - (p.lat - minLa) / (maxLa - minLa + 1e-9) * 220]);
  const grid = [1, 2, 3, 4, 5].map(i => `<path d="M${i * 77} 0V320M0 ${i * 53}H460" stroke="#DCEBE6" stroke-width="1"/>`).join("");
  const path = pts.map((p, i) => (i ? "L" : "M") + Math.round(p[0]) + " " + Math.round(p[1])).join("");
  const marks = pts.map((p, i) => {
    const x = Math.round(p[0]), y = Math.round(p[1]), name = route[i].name, w = name.length * 7.6 + 16, left = x > 300;
    return `<g><rect x="${left ? x - w - 18 : x + 18}" y="${y - 13}" width="${w}" height="26" rx="13" fill="#fff" stroke="#CFE3DE"/>
      <text x="${left ? x - w / 2 - 18 : x + 26 + (w - 16) / 2}" y="${y + 5}" text-anchor="middle" font-size="13" font-weight="600" fill="#0B2A43" font-family="Poppins,sans-serif">${esc(name)}</text>
      <circle cx="${x}" cy="${y}" r="13" fill="${i === 0 ? "#FFC857" : "#0E7C86"}" stroke="#fff" stroke-width="3"/>
      <text x="${x}" y="${y + 5}" text-anchor="middle" font-size="13" font-weight="700" fill="${i === 0 ? "#0B2A43" : "#fff"}" font-family="Poppins,sans-serif">${i === 0 ? "S" : i}</text></g>`;
  }).join("");
  $("map").innerHTML = `<rect width="460" height="320" rx="14" fill="#EAF5F1"/>${grid}<path d="${path}" fill="none" stroke="#FF6B4A" stroke-width="4" stroke-linecap="round" stroke-linejoin="round" stroke-dasharray="10 9"/>${marks}`;
}

function drawTimeline(rows) {
  let n = 0;
  $("timeline").innerHTML = rows.map((r, i) => {
    if (r.travel) {
      const icon = MICON[r.title.split(" ")[0]] || "\u27A1\uFE0F";
      return `<div class="leg">${icon} ${esc(r.title)} &middot; ${esc(rs(r.detail))}</div>`;
    }
    const first = i === 0, last = i === rows.length - 1;
    const pin = first ? '<div class="pin s">S</div>' : last ? '<div class="pin f">&#127937;</div>' : `<div class="pin">${++n}</div>`;
    return `<div class="stop">${pin}<div><div class="t">${esc(r.time)}</div><h3>${esc(r.title)}</h3>${r.detail ? `<div class="mut">${esc(rs(r.detail))}</div>` : ""}</div></div>`;
  }).join("");
}

async function makePlan() {
  show(3);
  $("planCity").textContent = $("city").value;
  $("planSub").textContent = MODES[state.mode][0] + " plan for " + $("hoursText").textContent + " and " + money(Number($("budget").value) || 0);
  ["result", "empty", "copy", "print"].forEach(id => { $(id).hidden = true; });
  $("loading").hidden = false;
  const body = new URLSearchParams({
    country: $("country").value, city: $("city").value, places: [...state.picked].join(","),
    hours: $("hours").value, budget: $("budget").value, mode: state.mode, vibes: [...state.vibes].join(",")
  });
  try {
    const j = await api("/api/plan", { method: "POST", body });
    $("loading").hidden = true;
    if (j.empty) { $("empty").textContent = j.message; $("empty").hidden = false; return; }
    const t = j.totals;
    $("tTime").textContent = Math.round(t.time) + " min";
    $("tCost").textContent = money(t.cost);
    $("tPlaces").textContent = t.visited + " of " + t.asked;
    drawTimeline(j.rows);
    drawMap(j.route);
    $("why").hidden = j.skipped.length === 0;
    $("whyText").textContent = j.skipped.map(n => n + " was skipped: it did not fit your time and budget along with the places that match your vibes better.").join(" ");
    state.text = j.rows.map(r => r.time + "  " + r.title + (r.detail ? " (" + rs(r.detail) + ")" : "")).join("\n") + "\n\nTotal: " + Math.round(t.time) + " min, " + money(t.cost);
    ["result", "copy", "print"].forEach(id => { $(id).hidden = false; });
    $("copy").textContent = "Copy plan";
  } catch (e) { $("loading").hidden = true; showError(e.message); }
}

// ===== Start the page and connect the buttons =====
async function init() {
  buildOptions();
  try {
    const j = await api("/api/cities");
    state.cities = j.cities;
    fillSelect($("country"), [...new Set(j.cities.map(x => x.country))]);
    fillCities();
    await loadPlaces();
  } catch (e) { showError(e.message); }
}

$("country").addEventListener("change", () => { fillCities(); loadPlaces(); });
$("city").addEventListener("change", loadPlaces);
$("next1").addEventListener("click", () => { summary(); show(2); });
$("hours").addEventListener("input", summary);
$("budget").addEventListener("input", summary);
$("back2").addEventListener("click", () => show(1));
$("make").addEventListener("click", makePlan);
$("again").addEventListener("click", () => { summary(); show(2); });
$("start").addEventListener("click", () => { state.picked.clear(); renderPlaces(); show(1); });
$("print").addEventListener("click", () => window.print());
$("copy").addEventListener("click", async () => {
  try { await navigator.clipboard.writeText(state.text); $("copy").textContent = "Copied"; }
  catch (e) { showError("Could not copy. Select the timeline and copy it by hand."); }
});
init();
