const $ = id => document.getElementById(id);
const VIBES = ["History", "Photo spots", "Spiritual", "Food", "Chill"];
// ===== Icons: simple line drawings (one colour, same as the text) =====
const ICON_PATHS = {
  landmark: '<path d="M3 21h18M5 21V10M9 21V10M15 21V10M19 21V10M12 3l9 5H3z"/>',
  camera: '<path d="M4 8h3l2-3h6l2 3h3v11H4z"/><circle cx="12" cy="13" r="3.5"/>',
  temple: '<path d="M4 21V13a8 8 0 0 1 16 0v8M2 21h20M12 5V2M10 21v-5a2 2 0 0 1 4 0v5"/>',
  food: '<path d="M3 11h18c0 5-4 8-9 8s-9-3-9-8zM8 6c0-1.5 1.5-1.5 1.5-3M13 6c0-1.5 1.5-1.5 1.5-3"/>',
  leaf: '<path d="M5 19c0-9 5-14 15-14 0 9-4 14-12 14M5 19l7-7"/>',
  bolt: '<path d="M13 2L4 14h7l-1 8 9-12h-7z"/>',
  coin: '<circle cx="12" cy="12" r="9"/><path d="M9 8h6M9 11h6M9 8c4 0 4 5 0 5l5 4"/>',
  scales: '<path d="M12 3v18M7 21h10M5 6h14M5 6l-3 7a3 3 0 0 0 6 0zM19 6l-3 7a3 3 0 0 0 6 0z"/>',
  train: '<rect x="5" y="3" width="14" height="14" rx="3"/><path d="M5 11h14M9 21l2-4M15 21l-2-4"/><circle cx="9" cy="14" r=".7"/><circle cx="15" cy="14" r=".7"/>',
  walk: '<circle cx="13" cy="4.5" r="1.8"/><path d="M12 8l-3 4 3 2v6M12 8l3 3 3 1M9 12l-2 6"/>',
  auto: '<path d="M3 17v-6l3-5h8l3 5h4v6h-2M3 11h14"/><circle cx="7" cy="17" r="1.8"/><circle cx="17" cy="17" r="1.8"/>',
  car: '<path d="M5 17H3v-5l2-5h14l2 5v5h-2M5 12h14"/><circle cx="7.5" cy="17" r="1.8"/><circle cx="16.5" cy="17" r="1.8"/>',
  bus: '<rect x="4" y="3" width="16" height="15" rx="3"/><path d="M4 11h16M7 21v-3M17 21v-3"/><circle cx="8" cy="14.5" r=".7"/><circle cx="16" cy="14.5" r=".7"/>',
  pin: '<path d="M12 21s7-6 7-11a7 7 0 0 0-14 0c0 5 7 11 7 11z"/><circle cx="12" cy="10" r="2.5"/>',
  compass: '<circle cx="12" cy="12" r="9"/><path d="M15.5 8.5l-2 5-5 2 2-5z"/>',
  ticket: '<path d="M3 9V6h18v3a2.5 2.5 0 0 0 0 5v3H3v-3a2.5 2.5 0 0 0 0-5zM14 6v2M14 11v2M14 16v1"/>',
  map: '<path d="M9 4L3 6v14l6-2 6 2 6-2V4l-6 2zM9 4v14M15 6v14"/>',
  bed: '<path d="M3 18V6M3 14h18v4M21 14v-3a3 3 0 0 0-3-3H11v6"/><circle cx="7" cy="10" r="1.8"/>',
  home: '<path d="M3 11l9-8 9 8M5 10v10h14V10M10 20v-6h4v6"/>',
  link: '<path d="M10 14a4 4 0 0 0 5.7 0l3-3a4 4 0 0 0-5.7-5.7l-1 1M14 10a4 4 0 0 0-5.7 0l-3 3a4 4 0 0 0 5.7 5.7l1-1"/>',
  flag: '<path d="M5 21V4M5 4h11l-2 4 2 4H5"/>',
  arrow: '<path d="M5 12h14M13 6l6 6-6 6"/>',
  moon: '<path d="M20 14.5A8 8 0 0 1 9.5 4 8 8 0 1 0 20 14.5z"/>',
  check: '<path d="M5 12l5 5 9-10"/>'
};
const icon = name => `<span class="ic" aria-hidden="true"><svg viewBox="0 0 24 24" focusable="false">${ICON_PATHS[name] || ICON_PATHS.arrow}</svg></span>`;
const fillStaticIcons = () => document.querySelectorAll("[data-icon]").forEach(el => { el.innerHTML = icon(el.dataset.icon); });

const VICON = ["landmark", "camera", "temple", "food", "leaf"];
const MODES = [["Fastest", "Saves minutes", "bolt"], ["Cheapest", "Saves rupees", "coin"], ["Balanced", "Best of both", "scales"]];
const MICON = {
  Walk: "walk", Auto: "auto", Cab: "car", Metro: "train",
  Volvo_Bus: "bus", Express_Train: "train", Outstation_Cab: "car"
};
const SUN = '<circle cx="258" cy="42" r="20" fill="#FFF6D6" opacity=".9"/>';
const SCENE = [
  SUN + '<path fill="#B5543A" d="M60 70h200v70H60zM60 70V58h16v12M92 70V58h16v12M124 70V58h16v12M156 70V58h16v12M188 70V58h16v12M220 70V58h16v12M244 70V58h16v12"/><path fill="#7A2E1E" d="M140 140v-30q20-26 40 0v30z"/><rect y="140" width="320" height="20" fill="#E0A96D"/>',
  SUN + '<rect x="92" y="32" width="136" height="14" fill="#B58B66"/><rect x="100" y="46" width="120" height="94" fill="#C9A27E"/><path fill="url(#g1)" d="M140 140v-50q20-30 40 0v50z"/><rect y="140" width="320" height="20" fill="#7BC47F"/>',
  SUN + '<path fill="#F3E9FF" d="M50 140v-24q20-30 40 0v24zM230 140v-24q20-30 40 0v24z"/><path fill="#fff" d="M90 140V100q70-100 140 0v40z"/><path stroke="#E0A800" stroke-width="3" d="M160 40V20"/><rect y="140" width="320" height="20" fill="#9E87D8"/>',
  SUN + '<path fill="#D9482B" d="M100 90h120a60 50 0 0 1-120 0z"/><path fill="none" stroke="#fff" stroke-width="4" stroke-linecap="round" d="M130 74q-8-12 0-22M160 70q-8-12 0-22M190 74q-8-12 0-22"/><rect y="140" width="320" height="20" fill="#B5643C"/>',
  SUN + '<rect y="120" width="320" height="40" fill="#4FB6B0"/><path fill="#FF9EBB" d="M160 124c-30-4-40-30-30-46 16 8 26 24 30 46 4-22 14-38 30-46 10 16 0 42-30 46z"/><path fill="#FFB6CB" d="M160 124c-12-18-12-40 0-62 12 22 12 44 0 62z"/>'
];

const state = { cities: [], places: [], picked: new Set(), vibes: new Set(), mode: 2, text: "", map: null };

// Scenic hero backgrounds per city
const CITY_HERO = {
  Delhi: "https://upload.wikimedia.org/wikipedia/commons/thumb/0/09/India_Gate_in_New_Delhi_03-2016.jpg/1280px-India_Gate_in_New_Delhi_03-2016.jpg",
  Delhi_Weekend: "https://upload.wikimedia.org/wikipedia/commons/thumb/b/bd/Taj_Mahal%2C_Agra%2C_India_edit3.jpg/1280px-Taj_Mahal%2C_Agra%2C_India_edit3.jpg",
  Jaipur: "https://upload.wikimedia.org/wikipedia/commons/thumb/9/98/Hawa_Mahal_2011.jpg/1280px-Hawa_Mahal_2011.jpg",
  Agra: "https://upload.wikimedia.org/wikipedia/commons/thumb/b/bd/Taj_Mahal%2C_Agra%2C_India_edit3.jpg/1280px-Taj_Mahal%2C_Agra%2C_India_edit3.jpg",
  Rishikesh: "https://upload.wikimedia.org/wikipedia/commons/thumb/7/74/Laxman_Jhula%2C_Rishikesh.jpg/1280px-Laxman_Jhula%2C_Rishikesh.jpg",
  Manali: "https://upload.wikimedia.org/wikipedia/commons/thumb/0/03/Manali_City.jpg/1280px-Manali_City.jpg"
};

// Exact mapping to your downloaded local image files in web/img/
const LOCAL_IMAGE_MAP = {
  "Rajiv_Chowk": "Rajiv_Chowk.jpeg",
  "India_Gate": "India_gate.jpeg",
  "Red_Fort": "Red_Fort.jpeg",
  "Qutub_Minar": "Qutub_minar.jpeg",
  "Lotus_Temple": "Lotus_Temple.jpeg",
  "ISKCON_Temple": "ISKCON_Temple.jpeg",
  "Humayuns_Tomb": "Humayuns_Tomb.jpeg",
  "Akshardham_Temple": "Akshardham_Temple.png",
  "Jama_Masjid": "Jama_Masjid.jpeg",
  "Chandni_Chowk": "Chandni_Chowk.jpeg",
  "Lodhi_Garden": "Lodhi_Garden.jpeg",
  "Hauz_Khas_Village": "Hauz_Khas.png",
  "National_Museum": "National_Museum.jpeg",
  
  "Hawa_Mahal": "Hawa_Mahal.jpeg",
  "Amber_Fort": "Amber_Fort.jpg",
  "City_Palace_Jaipur": "City_Palace_Jaipur.jpeg",
  "Jantar_Mantar": "Jantar_Mantar.jpeg",
  "Nahargarh_Fort": "Nahargarh_Fort.jpeg",
  "Jal_Mahal": "Jal_Mahal.avif",
  "Albert_Hall_Museum": "Albert_Hall_Museum.jpg",

  "Taj_Mahal": "Taj_Mahal.jpg",
  "Agra_Fort": "Agra_Fort.jpeg",
  "Mehtab_Bagh": "Mehtab_Bagh.avif",
  "Itmad_ud_Daulah": "Itmad_ud_Daulah.jpeg",
  "Fatehpur_Sikri": "Fatehpur_Sikri.jpeg",

  "Rishikesh_Bus_Stand": "Rishikesh_Bus_Stand.jpeg",
  "Laxman_Jhula": "Laxman_Jhula.jpeg",
  "Ram_Jhula": "Ram_Jhula.jpeg",
  "Parmarth_Niketan": "Parmarth_Niketan.jpeg",
  "Beatles_Ashram": "Beatles_Ashram.jpeg",
  "Triveni_Ghat": "Triveni_Ghat.jpeg",
  "Neer_Garh_Waterfall": "Neer_Garh_Waterfall.jpeg",

  "Manali_Mall_Road": "Manali_Mall_Road.jpeg",
  "Hadimba_Devi_Temple": "Hadimba_Devi_Temple.jpeg",
  "Solang_Valley": "Solang_Valley.jpeg",
  "Old_Manali_Cafes": "Old_Manali_Cafes.jpeg",
  "Jogini_Waterfall": "Jogini_Waterfall.jpeg",
  "Vashisht_Hot_Springs": "Vashisht_Hot_Springs.jpeg",
  "Manu_Temple": "Manu_Temple.jpeg",
  
  "New_Delhi_Railway_Station": "New_Delhi_Railway_Station.jpeg",
  "Neemrana_Fort_Palace": "Neemrana_Fort_Palace.avif",
  "Taj_Mahal_Agra": "Taj_Mahal_Agra.jpeg",
  "Mussoorie_Mall_Road": "Mussoorie_Mall_Road.jpeg"
};

// Order in which photo files are tried for a place: the name in LOCAL_IMAGE_MAP first,
// then the same name with other file types, then the place key with every file type.
const IMAGE_TYPES = ["jpg", "jpeg", "png", "webp", "avif"];
function imageCandidates(key) {
  const mapped = LOCAL_IMAGE_MAP[key];
  const list = mapped ? [mapped] : [];
  const stems = mapped ? [mapped.replace(/\.[^.]+$/, ""), key] : [key];
  stems.forEach(stem => IMAGE_TYPES.forEach(ext => list.push(`${stem}.${ext}`)));
  return [...new Set(list)];
}
function attachImageFallback(img) {
  const list = imageCandidates(img.dataset.key);
  let next = 1;
  img.addEventListener("error", () => {
    if (next < list.length) img.src = "img/" + list[next++];
    else img.style.opacity = "0";          // no photo found: the drawn scene stays visible
  });
}

function updateHeroBackground(city) {
  const hero = document.querySelector(".hero");
  const imgUrl = CITY_HERO[city] || CITY_HERO.Delhi;
  hero.style.backgroundImage = `linear-gradient(180deg, rgba(11,42,67,0.72) 0%, rgba(14,110,126,0.58) 65%, rgba(11,42,67,0.85) 100%), url("${imgUrl}")`;
}

const esc = s => String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const rs = s => String(s).replace(/Rs (\d)/g, "\u20B9$1");
const money = n => "\u20B9" + Math.round(n).toLocaleString("en-IN");

// ===== External Deep-Link Builders (Google Maps & Booking Platforms) =====
const GMAPS_MAX_STOPS = 11;   // origin + 9 waypoints + destination
function googleMapsFullUrl(allStops) {
  const route = allStops.slice(0, GMAPS_MAX_STOPS);
  const origin = `${route[0].lat},${route[0].lon}`;
  const dest = `${route[route.length - 1].lat},${route[route.length - 1].lon}`;
  const waypoints = route.slice(1, -1).map(p => `${p.lat},${p.lon}`).join("|");
  let url = `https://www.google.com/maps/dir/?api=1&origin=${origin}&destination=${dest}`;
  if (waypoints) url += `&waypoints=${encodeURIComponent(waypoints)}`;
  return url;
}

function googleMapsLegUrl(r) {
  const tmode = r.mode === "Walk" ? "walking" : (r.mode === "Metro" || r.mode === "Express_Train" || r.mode === "Volvo_Bus") ? "transit" : "driving";
  return `https://www.google.com/maps/dir/?api=1&origin=${r.fromLat},${r.fromLon}&destination=${r.toLat},${r.toLon}&travelmode=${tmode}`;
}

function uberRideUrl(r) {
  return `https://m.uber.com/ul/?action=setPickup&pickup[latitude]=${r.fromLat}&pickup[longitude]=${r.fromLon}&dropoff[latitude]=${r.toLat}&dropoff[longitude]=${r.toLon}&dropoff[nickname]=${encodeURIComponent(r.place)}`;
}

function googleMapsPlaceUrl(name, city) {
  return `https://www.google.com/maps/search/?api=1&query=${encodeURIComponent(name.replace(/_/g, " ") + ", " + city.replace(/_/g, " "))}`;
}

function buildBookingHub(city) {
  const cleanCity = city === "Delhi_Weekend" ? "Jaipur Agra Rishikesh" : city.replace(/_/g, " ");
  const qCity = encodeURIComponent(cleanCity);
  const slug = cleanCity.split(" ")[0].toLowerCase();
  $("bookCityName").textContent = cleanCity;
  $("bookHub").innerHTML = `
    <a class="book-btn" href="https://www.booking.com/searchresults.html?ss=${qCity}" target="_blank" rel="noopener">${icon("bed")} Hotels (Booking.com)</a>
    <a class="book-btn" href="https://www.zostel.com/zostel/${slug}/" target="_blank" rel="noopener">${icon("home")} Hostels (Zostel)</a>
    <a class="book-btn" href="https://www.makemytrip.com/railways/" target="_blank" rel="noopener">${icon("train")} Trains (MakeMyTrip)</a>
    <a class="book-btn" href="https://www.redbus.in/" target="_blank" rel="noopener">${icon("bus")} Buses (redBus)</a>
  `;
}

// ===== Helpers =====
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
  try { r = await fetch(path, options); } catch (e) { throw new Error("Cannot reach the server. Is ./server running?"); }
  const j = await r.json();
  if (!j.ok) throw new Error(j.error || "Something went wrong");
  return j;
}

const fillSelect = (el, values) => {
  el.innerHTML = values.map(v => `<option value="${esc(v)}">${esc(v.replace(/_/g, " "))}</option>`).join("");
};
const fillCities = () => fillSelect($("city"), state.cities.filter(x => x.country === $("country").value).map(x => x.city));

// ===== Step 1: City, Presets & Places =====
function buildPresets() {
  const presets = [
    { icon: "landmark", label: "Top Heritage", vibeIdx: 0 },
    { icon: "temple", label: "Spiritual Trail", vibeIdx: 2 },
    { icon: "leaf", label: "Chill & Photos", vibeIdx: 4 }
  ];
  $("presets").innerHTML = presets.map((pr, i) => `<button type="button" class="chip" data-preset="${i}">${icon(pr.icon)} ${pr.label}</button>`).join("");
  document.querySelectorAll("[data-preset]").forEach(btn => btn.addEventListener("click", () => {
    const vIdx = presets[Number(btn.dataset.preset)].vibeIdx;
    state.picked.clear();
    state.vibes.clear();
    state.vibes.add(vIdx);
    const ranked = [...state.places.slice(1)].sort((a, b) => b.vibes[vIdx] - a.vibes[vIdx]).slice(0, 4);
    ranked.forEach(p => state.picked.add(p.id));
    renderPlaces();
    buildOptions();
  }));
}

async function loadPlaces(preselectIds = null) {
  const city = $("city").value;
  updateHeroBackground(city);
  try {
    const j = await api(`/api/places?country=${encodeURIComponent($("country").value)}&city=${encodeURIComponent(city)}`);
    state.places = j.places;
    state.picked.clear();
    if (preselectIds) {
      preselectIds.forEach(id => { if (state.places.some(p => p.id === id)) state.picked.add(id); });
    }
    $("startnote").textContent = "You start at " + state.places[0].name.replace(/_/g, " ") + ". Tick the places you want to see or pick a quick preset.";
    buildPresets();
    renderPlaces();
  } catch (e) { showError(e.message); }
}

function renderPlaces() {
  const city = $("city").value;
  
  $("grid").innerHTML = state.places.slice(1).map(p => {
    const main = p.vibes.indexOf(Math.max(...p.vibes));
    const tags = p.vibes.map((v, i) => [v, i]).sort((a, b) => b[0] - a[0]).slice(0, 2)
      .map(x => `<span class="tag">${icon(VICON[x[1]])} ${VIBES[x[1]]}</span>`).join("");
    const on = state.picked.has(p.id);
    
    return `<label class="card${on ? " on" : ""}">
      <input class="vh" type="checkbox" data-id="${p.id}" ${on ? "checked" : ""}>
      <div class="media">
        <svg viewBox="0 0 320 160" preserveAspectRatio="xMidYMid slice" aria-hidden="true"><rect width="320" height="160" fill="url(#g${main})"/>${SCENE[main]}</svg>
        <img data-key="${esc(p.key)}" src="img/${esc(imageCandidates(p.key)[0])}" alt="${esc(p.name.replace(/_/g, " "))}" loading="lazy">
        <span class="badge" aria-hidden="true">${on ? "&#10003;" : "+"}</span>
      </div>
      <div class="body">
        <h3>${esc(p.name.replace(/_/g, " "))}</h3>
        <div class="tags">${tags}</div>
        <div class="time">About ${p.visit} min &middot; ${p.ticket > 0 ? money(p.ticket) + " entry" : "Free entry"}</div>
        <div class="mini-links">
          <a class="mini-link" href="${googleMapsPlaceUrl(p.name, city)}" target="_blank" rel="noopener" onclick="event.stopPropagation()">${icon("pin")} Google Maps</a>
        </div>
      </div></label>`;
  }).join("");

  document.querySelectorAll("#grid img").forEach(attachImageFallback);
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

// ===== Step 2: Limits =====
function buildOptions() {
  $("modes").innerHTML = MODES.map((m, i) => `<label class="opt${i === state.mode ? " on" : ""}"><input class="vh" type="radio" name="mode" value="${i}" ${i === state.mode ? "checked" : ""}><b>${icon(m[2])} ${m[0]}</b><small>${m[1]}</small></label>`).join("");
  $("vibes").innerHTML = VIBES.map((v, i) => `<label class="opt${state.vibes.has(i) ? " on" : ""}"><input class="vh" type="checkbox" value="${i}" ${state.vibes.has(i) ? "checked" : ""}>${icon(VICON[i])} ${v}</label>`).join("");
  $("chips").innerHTML = [500, 1000, 2500, 5000, 10000].map(v => `<button type="button" class="chip" data-v="${v}">${money(v)}</button>`).join("");
  document.querySelectorAll("#modes input").forEach(r => r.addEventListener("change", () => { state.mode = Number(r.value); buildOptions(); }));
  document.querySelectorAll("#vibes input").forEach(c => c.addEventListener("change", () => {
    if (c.checked) state.vibes.add(Number(c.value)); else state.vibes.delete(Number(c.value));
    c.closest(".opt").classList.toggle("on", c.checked);
  }));
  document.querySelectorAll(".chip[data-v]").forEach(c => c.addEventListener("click", () => { $("budget").value = c.dataset.v; summary(); }));
  document.querySelectorAll(".chip[data-h]").forEach(c => c.addEventListener("click", () => { $("hours").value = c.dataset.h; summary(); }));
}

function summary() {
  const h = Number($("hours").value);
  const days = Math.max(1, Math.ceil(h / 10));
  $("hoursText").textContent = `${days} ${days === 1 ? "Day" : "Days"} (${h} hrs active)`;
  $("sumCity").textContent = $("city").value.replace(/_/g, " ") + ", " + $("country").value;
  $("sumPlaces").textContent = state.picked.size + " selected";
  $("sumTime").textContent = $("hoursText").textContent;
  $("sumBudget").textContent = money(Number($("budget").value) || 0);
}

// ===== Step 3: Interactive Leaflet Map & Timeline with Deep Links =====
function drawMap(route) {
  const all = $("gmapsAll");
  all.href = googleMapsFullUrl(route);
  all.innerHTML = icon("map") + (route.length > GMAPS_MAX_STOPS
    ? ` Open the first ${GMAPS_MAX_STOPS} stops in Google Maps`
    : " Open Full Route in Google Maps");
  if (state.map) {
    state.map.remove();
    state.map = null;
  }
  $("map").innerHTML = "";
  if (typeof L === "undefined") {          // no internet, so the map library did not load
    $("map").innerHTML = '<p class="map-off">The map needs an internet connection. The timeline and the Google Maps link still work.</p>';
    return;
  }
  const latlngs = route.map(p => [p.lat, p.lon]);
  state.map = L.map("map").setView(latlngs[0], 12);
  L.tileLayer("https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png", {
    attribution: "&copy; OpenStreetMap contributors"
  }).addTo(state.map);

  L.polyline(latlngs, { color: "#FF6B4A", weight: 4, dashArray: "8, 8" }).addTo(state.map);

  route.forEach((p, i) => {
    const label = i === 0 ? `Start: ${p.name}` : `Stop ${i}: ${p.name}`;
    L.marker([p.lat, p.lon]).addTo(state.map).bindPopup(`<b>${esc(label.replace(/_/g, " "))}</b>`);
  });

  if (latlngs.length > 1) {
    state.map.fitBounds(L.latLngBounds(latlngs), { padding: [30, 30] });
  }
  state.map.invalidateSize();
}

function drawTimeline(rows, city) {
  let n = 0, curDay = 0;
  $("timeline").innerHTML = rows.map((r, i) => {
    let dayHeader = "";
    if (r.day && r.day !== curDay) {
      curDay = r.day;
      dayHeader = `<div class="day-head">Day ${curDay}</div>`;
    }
    if (r.night) {
      return dayHeader + `<div class="night">${icon("moon")} ${esc(r.title)} &middot; ${esc(r.detail)}</div>`;
    }
    if (r.travel) {
      const modeIcon = icon(MICON[r.mode] || "arrow");
      const rideBtn = (r.mode === "Cab" || r.mode === "Auto" || r.mode === "Outstation_Cab")
        ? `<a class="mini-link ride" href="${uberRideUrl(r)}" target="_blank" rel="noopener">${icon("car")} Book Cab</a>`
        : "";
      return dayHeader + `<div class="leg">
        <div>${modeIcon} ${esc(r.title.replace(/_/g, " "))} &middot; ${esc(rs(r.detail))}</div>
        <div class="mini-links">
          <a class="mini-link" href="${googleMapsLegUrl(r)}" target="_blank" rel="noopener">${icon("compass")} Navigate</a>
          ${rideBtn}
        </div>
      </div>`;
    }
    const first = i === 0, last = i === rows.length - 1;
    const pin = first ? '<div class="pin s">S</div>' : last ? `<div class="pin f">${icon("flag")}</div>` : `<div class="pin">${++n}</div>`;
    let links = "";
    if (!last && r.place) {
      links += `<a class="mini-link" href="${googleMapsPlaceUrl(r.place, city)}" target="_blank" rel="noopener">${icon("pin")} Maps</a>`;
      if (!first && r.ticket > 0) {
        links += `<a class="mini-link ride" href="https://asi.payumoney.com/" target="_blank" rel="noopener">${icon("ticket")} Book Ticket</a>`;
      }
    }
    return dayHeader + `<div class="stop">${pin}<div>
      <div class="t">${esc(r.time)}</div>
      <h3>${esc(r.title.replace(/_/g, " "))}</h3>
      ${r.detail ? `<div class="mut">${esc(rs(r.detail))}</div>` : ""}
      ${links ? `<div class="mini-links">${links}</div>` : ""}
    </div></div>`;
  }).join("");
}

function shareUrl() {
  const p = new URLSearchParams({
    country: $("country").value, city: $("city").value, places: [...state.picked].join(","),
    hours: $("hours").value, budget: $("budget").value, mode: state.mode, vibes: [...state.vibes].join(",")
  });
  return `${location.origin}${location.pathname}?${p.toString()}`;
}

async function makePlan() {
  show(3);
  const city = $("city").value;
  $("planCity").textContent = "Your trip in " + city.replace(/_/g, " ");
  $("planSub").textContent = MODES[state.mode][0] + " plan for " + $("hoursText").textContent + " and " + money(Number($("budget").value) || 0);
  ["result", "empty", "copy", "print", "share"].forEach(id => { $(id).hidden = true; });
  $("loading").hidden = false;

  const body = new URLSearchParams({
    country: $("country").value, city, places: [...state.picked].join(","),
    hours: $("hours").value, budget: $("budget").value, mode: state.mode, vibes: [...state.vibes].join(",")
  });
  history.replaceState(null, "", "?" + body.toString());

  try {
    const j = await api("/api/plan", { method: "POST", body });
    $("loading").hidden = true;
    if (j.empty) { $("empty").textContent = j.message; $("empty").hidden = false; return; }
    const t = j.totals;
    $("algoBadge").textContent = "Engine: " + j.algo;
    $("tTime").textContent = Math.round(t.time) + " min";
    $("tCost").textContent = money(t.cost);
    $("tPlaces").textContent = t.visited + " of " + t.asked;
    drawTimeline(j.rows, city);
    buildBookingHub(city);
    $("why").hidden = j.skipped.length === 0;
    $("whyText").textContent = j.skipped.map(n => n.replace(/_/g, " ") + " was skipped: it did not fit your time and budget along with the places that match your vibes better.").join(" ");
    state.text = j.rows.map(r => (r.day ? `[Day ${r.day}] ` : "") + r.time + "  " + r.title.replace(/_/g, " ") + (r.detail ? " (" + rs(r.detail) + ")" : "")).join("\n") + "\n\nTotal: " + Math.round(t.time) + " min, " + money(t.cost);
    ["result", "copy", "print", "share"].forEach(id => { $(id).hidden = false; });
    setTimeout(() => drawMap(j.route), 50);
  } catch (e) { $("loading").hidden = true; showError(e.message); }
}

// ===== Init & URL State Restore =====
async function init() {
  fillStaticIcons();
  buildOptions();
  try {
    const j = await api("/api/cities");
    state.cities = j.cities;
    fillSelect($("country"), [...new Set(j.cities.map(x => x.country))]);

    const q = new URLSearchParams(location.search);
    if (q.has("country") && [...$("country").options].some(o => o.value === q.get("country"))) {
      $("country").value = q.get("country");
    }
    fillCities();
    if (q.has("city") && [...$("city").options].some(o => o.value === q.get("city"))) {
      $("city").value = q.get("city");
    }

    const ids = q.get("places") ? q.get("places").split(",").map(Number).filter(Number.isInteger) : null;
    await loadPlaces(ids);

    if (q.has("hours")) $("hours").value = q.get("hours");
    if (q.has("budget")) $("budget").value = q.get("budget");
    if (q.has("mode") && [0, 1, 2].includes(Number(q.get("mode")))) { state.mode = Number(q.get("mode")); buildOptions(); }
    if (q.get("vibes")) {
      q.get("vibes").split(",").map(Number).filter(v => Number.isInteger(v) && v >= 0 && v <= 4).forEach(v => state.vibes.add(v));
      buildOptions();
    }
    summary();
    if (ids && ids.length > 0) makePlan();
  } catch (e) { showError(e.message); }
}

$("country").addEventListener("change", () => { fillCities(); loadPlaces(); });
$("city").addEventListener("change", () => loadPlaces());
$("next1").addEventListener("click", () => { summary(); show(2); });
$("hours").addEventListener("input", summary);
$("budget").addEventListener("input", summary);
$("back2").addEventListener("click", () => show(1));
$("make").addEventListener("click", makePlan);
$("again").addEventListener("click", () => { summary(); show(2); });
$("start").addEventListener("click", () => { state.picked.clear(); history.replaceState(null, "", location.pathname); renderPlaces(); show(1); });
$("print").addEventListener("click", () => window.print());
$("share").addEventListener("click", async () => {
  try { await navigator.clipboard.writeText(shareUrl()); $("share").innerHTML = icon("check") + " Link copied!"; setTimeout(() => { $("share").innerHTML = icon("link") + " Share trip link"; }, 2200); }
  catch (e) { showError("Copy the URL from your browser address bar to share."); }
});
$("copy").addEventListener("click", async () => {
  try { await navigator.clipboard.writeText(state.text); $("copy").textContent = "Copied"; }
  catch (e) { showError("Could not copy. Select the timeline and copy it by hand."); }
});
init();