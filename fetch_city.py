#!/usr/bin/env python3
"""
fetch_city.py - makes the data folder for a city, so you do not type data by hand.

Examples (run in the project folder, next to the data folder):
  python3 fetch_city.py India Delhi --start "Rajiv Chowk" --email you@example.com
  python3 fetch_city.py India Delhi --key YOUR_OPENTRIPMAP_KEY --email you@example.com
  python3 fetch_city.py India Delhi --add "Akshardham Temple" --email you@example.com

What it does:
  1. Nominatim (OpenStreetMap) finds the city centre and your start point.
  2. OpenTripMap (if you give a key) or Overpass (no key) finds famous places near it.
  3. It writes data/<Country>/<City>/places.txt, adds the city to data/index.txt,
     and copies a vehicles.txt if the city has none.

Every answer from the services is saved in data/cache, so a second run, and your
demo, work without internet. Use --refresh to ask the services again.
Only Python 3 is needed. No extra packages.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

ROOT = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(ROOT, "data")
NOMINATIM = "https://nominatim.openstreetmap.org/search"
OTM = "https://api.opentripmap.com/0.1/en/places/radius"
OVERPASS = "https://overpass-api.de/api/interpreter"

DEFAULT_VEHICLES = """4
Walk 5 0 0 1.2 0
Auto 20 30 15 1.3 3
Cab 22 50 18 1.3 5
Metro 32 10 3 1.25 8
"""


class Fetcher:
    """Asks a web service, saves the answer, and waits so we stay under the rate limits."""

    def __init__(self, email="", refresh=False, debug=False):
        self.email = email
        self.refresh = refresh
        self.debug = debug

    def get(self, url, post=None):
        key = hashlib.sha1((url + (post or "")).encode("utf-8")).hexdigest()[:16]
        path = os.path.join(DATA, "cache", key + ".json")
        if os.path.exists(path) and not self.refresh:
            with open(path, encoding="utf-8") as f:
                return json.load(f)

        agent = "YatraMitra-student-project/1.0"
        if self.email:
            agent += " (" + self.email + ")"
        data = post.encode("utf-8") if post else None
        request = urllib.request.Request(url, data=data, headers={"User-Agent": agent})
        if self.debug:
            print("ASK  ", re.sub(r"apikey=[^&]+", "apikey=***", url))
        try:
            with urllib.request.urlopen(request, timeout=40) as r:
                answer = json.loads(r.read().decode("utf-8"))
        except urllib.error.HTTPError as e:
            hint = ""
            if e.code == 403:
                hint = " (the service refused us: use --email so the User-Agent names you)"
            if e.code == 429:
                hint = " (too many requests: wait a few minutes and try again)"
            sys.exit("The service answered HTTP %d%s" % (e.code, hint))
        except (urllib.error.URLError, TimeoutError) as e:
            sys.exit("Could not reach the service: %s. Check your internet." % e)

        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            json.dump(answer, f)
        time.sleep(1.1)          # Nominatim allows one request per second at most
        return answer


def clean(name):
    """Names in our data files have no spaces and only plain letters and digits."""
    s = re.sub(r"[^A-Za-z0-9 ]+", "", name or "").strip()
    return re.sub(r"\s+", "_", s)


def has(text, words):
    return any(w in text for w in words)


def visit_minutes(text):
    if has(text, ["museum", "gallery"]):
        return 90
    if has(text, ["fort", "castle", "palace", "archaeolog", "monument", "tomb", "ruins"]):
        return 75
    if has(text, ["worship", "temple", "religio", "church", "mosque", "shrine", "gurdwara"]):
        return 45
    if has(text, ["park", "garden", "nature", "lake", "beach"]):
        return 60
    if has(text, ["viewpoint"]):
        return 30
    return 60


def vibes(text):
    """History, photo spots, spiritual, food, chill - a rough guess from the place type."""
    history = 9 if has(text, ["histor", "fort", "castle", "palace", "archaeolog", "monument",
                               "tomb", "museum", "ruins", "memorial"]) else 2
    photo = 8 if has(text, ["viewpoint", "monument", "tomb", "palace", "fort", "attraction"]) else 5
    spiritual = 9 if has(text, ["worship", "temple", "religio", "church", "mosque", "shrine",
                                 "gurdwara"]) else 1
    food = 6 if has(text, ["market", "restaurant", "food", "bazaar"]) else 1
    chill = 9 if has(text, ["park", "garden", "lake", "beach", "nature"]) else 4
    return [history, photo, spiritual, food, chill]


def geocode(f, query):
    url = NOMINATIM + "?" + urllib.parse.urlencode({"q": query, "format": "jsonv2", "limit": 1})
    found = f.get(url)
    if not found:
        return None
    r = found[0]
    return {"lat": float(r["lat"]), "lon": float(r["lon"]),
            "text": (str(r.get("category", "")) + " " + str(r.get("type", ""))).lower()}


def famous_otm(f, lat, lon, radius, key, wanted):
    """OpenTripMap: places ranked by popularity (rate 1 to 3, 'h' means heritage)."""
    out = []
    for rate in ("2", None):
        q = {"radius": radius, "lon": lon, "lat": lat, "kinds": "interesting_places",
             "format": "json", "limit": 100, "apikey": key}
        if rate:
            q["rate"] = rate
        items = f.get(OTM + "?" + urllib.parse.urlencode(q))
        out = []
        for it in items:
            point = it.get("point") or {}
            if not it.get("name") or "lat" not in point:
                continue
            rate_text = str(it.get("rate", "0"))
            score = (int(rate_text[0]) if rate_text[:1].isdigit() else 0) + (0.5 if "h" in rate_text else 0)
            out.append({"name": it["name"], "lat": point["lat"], "lon": point["lon"], "score": score,
                        "text": (it.get("kinds") or "").replace("_", " ").lower(), "ticket": 0})
        if len(out) >= wanted:
            break
    return out


def number_in(text):
    m = re.search(r"\d+(\.\d+)?", text or "")
    return int(float(m.group())) if m else 0


def famous_overpass(f, lat, lon, radius, wanted):
    """Overpass (no key): tourist places, historic places and worship places with a Wikipedia entry."""
    around = "(around:%d,%f,%f)" % (radius, lat, lon)
    query = ('[out:json][timeout:25];('
             'nwr["tourism"~"attraction|museum|viewpoint|gallery"]["name"]' + around + ';'
             'nwr["historic"~"fort|castle|monument|memorial|archaeological_site|ruins|tomb"]["name"]' + around + ';'
             'nwr["amenity"="place_of_worship"]["wikidata"]["name"]' + around + ';'
             ');out center 200;')
    answer = f.get(OVERPASS + "?" + urllib.parse.urlencode({"data": query}))
    out = []
    for el in answer.get("elements", []):
        tags = el.get("tags", {})
        name = tags.get("name:en") or tags.get("name")
        la = el.get("lat", (el.get("center") or {}).get("lat"))
        lo = el.get("lon", (el.get("center") or {}).get("lon"))
        if not name or la is None or lo is None:
            continue
        score = (2 if ("wikipedia" in tags or "wikidata" in tags) else 0)
        score += 1 if "heritage" in tags else 0
        score += 1 if tags.get("tourism") == "attraction" else 0
        text = " ".join(tags.get(k, "") for k in ("tourism", "historic", "amenity", "religion",
                                                    "leisure", "building")).lower()
        ticket = number_in(tags.get("charge")) if tags.get("fee") == "yes" else 0
        out.append({"name": name, "lat": la, "lon": lo, "score": score, "text": text, "ticket": ticket})
    return out


def pick_places(candidates, count):
    seen = set()
    picked = []
    for c in sorted(candidates, key=lambda c: -c["score"]):
        c["name"] = clean(c["name"])
        if not c["name"] or c["name"].lower() in seen:
            continue
        seen.add(c["name"].lower())
        picked.append(c)
        if len(picked) == count:
            break
    return picked


def city_folder(country, city):
    return os.path.join(DATA, clean(country), clean(city))


def write_city(country, city, start, picked):
    folder = city_folder(country, city)
    os.makedirs(folder, exist_ok=True)
    lines = [str(len(picked) + 1),
             "%s %.6f %.6f 0 0 0 0 0 0 0" % (start["name"], start["lat"], start["lon"])]
    for p in picked:
        v = " ".join(str(x) for x in vibes(p["text"]))
        lines.append("%s %.6f %.6f %d %d %s" % (p["name"], p["lat"], p["lon"],
                                                 visit_minutes(p["text"]), p["ticket"], v))
    with open(os.path.join(folder, "places.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    vehicles = os.path.join(folder, "vehicles.txt")
    if not os.path.exists(vehicles):
        template = os.path.join(DATA, "India", "Delhi", "vehicles.txt")
        if os.path.exists(template):
            shutil.copy(template, vehicles)
        else:
            with open(vehicles, "w") as f:
                f.write(DEFAULT_VEHICLES)
        print("Made vehicles.txt from a template. Edit the speeds and fares for this city.")


def update_index(country, city):
    path = os.path.join(DATA, "index.txt")
    entries = []
    if os.path.exists(path):
        parts = open(path).read().split()
        try:
            n = int(parts[0])
            entries = [(parts[1 + 2 * i], parts[2 + 2 * i]) for i in range(n)]
        except (ValueError, IndexError):
            sys.exit("data/index.txt looks wrong. Fix it first, then run again.")
    entry = (clean(country), clean(city))
    if entry not in entries:
        entries.append(entry)
    with open(path, "w") as f:
        f.write(str(len(entries)) + "\n" + "".join("%s %s\n" % e for e in entries))


def add_place(f, country, city, name):
    path = os.path.join(city_folder(country, city), "places.txt")
    if not os.path.exists(path):
        sys.exit("No places.txt for this city yet. Run without --add first.")
    lines = open(path, encoding="utf-8").read().split("\n")
    lines = [ln for ln in lines if ln.strip()]
    new_name = clean(name)
    if not new_name:
        sys.exit("Use plain English letters in the place name.")
    if new_name.lower() in [ln.split()[0].lower() for ln in lines[1:]]:
        sys.exit(new_name + " is already in places.txt")
    found = geocode(f, "%s, %s, %s" % (name, city, country))
    if not found:
        sys.exit("Could not find '%s' in %s" % (name, city))
    text = found["text"] + " " + name.lower()
    v = " ".join(str(x) for x in vibes(text))
    lines.append("%s %.6f %.6f %d 0 %s" % (new_name, found["lat"], found["lon"], visit_minutes(text), v))
    lines[0] = str(len(lines) - 1)
    with open(path, "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    print("Added %s (visit time and vibe scores are a guess; ticket is 0, edit if needed)" % new_name)


def main():
    ap = argparse.ArgumentParser(description="Make the data folder for a city from free map services")
    ap.add_argument("country")
    ap.add_argument("city")
    ap.add_argument("--start", help="your start point, for example \"Rajiv Chowk\" (default: city centre)")
    ap.add_argument("--count", type=int, default=12, help="how many famous places (default 12)")
    ap.add_argument("--radius", type=int, default=12000, help="search radius in metres (default 12000)")
    ap.add_argument("--key", default=os.environ.get("OPENTRIPMAP_KEY", ""),
                    help="OpenTripMap key (or set OPENTRIPMAP_KEY). Without it, Overpass is used")
    ap.add_argument("--email", default="", help="your email, added to the User-Agent (the services ask for it)")
    ap.add_argument("--add", help="add one place by name to an existing city")
    ap.add_argument("--refresh", action="store_true", help="ask the services again, ignore saved answers")
    ap.add_argument("--debug", action="store_true", help="print every request")
    a = ap.parse_args()

    f = Fetcher(a.email, a.refresh, a.debug)
    if a.add:
        add_place(f, a.country, a.city, a.add)
        return

    centre = geocode(f, "%s, %s" % (a.city, a.country))
    if not centre:
        sys.exit("Could not find the city '%s, %s'" % (a.city, a.country))
    start = {"name": "City_Center", "lat": centre["lat"], "lon": centre["lon"]}
    if a.start:
        s = geocode(f, "%s, %s, %s" % (a.start, a.city, a.country))
        if not s:
            sys.exit("Could not find the start point '%s'" % a.start)
        start = {"name": clean(a.start) or "Start", "lat": s["lat"], "lon": s["lon"]}

    wanted = max(3, min(a.count, 15))
    if a.key:
        candidates = famous_otm(f, centre["lat"], centre["lon"], a.radius, a.key, wanted)
        source = "OpenTripMap"
    else:
        candidates = famous_overpass(f, centre["lat"], centre["lon"], a.radius, wanted)
        source = "Overpass"
    picked = pick_places(candidates, wanted)
    if len(picked) < 3:
        sys.exit("Found only %d places with %s. Try a bigger --radius." % (len(picked), source))

    write_city(a.country, a.city, start, picked)
    update_index(a.country, a.city)
    print("%s: %d places from %s, start point %s" % (a.city, len(picked), source, start["name"]))
    for p in picked:
        print("  %-28s visit %3d min  vibes %s" % (p["name"], visit_minutes(p["text"]), vibes(p["text"])))
    print("\nSaved data/%s/%s/places.txt. Run the main program and choose the city." % (clean(a.country), clean(a.city)))
    print("Visit times, ticket prices and vibe scores are guesses from the place type. Check them.")


if __name__ == "__main__":
    main()
