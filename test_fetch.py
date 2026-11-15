"""Tests fetch_city.py with fake web services (no internet needed), then runs the C++ program on the result."""
import io, json, os, subprocess, sys, urllib.parse, urllib.request
import fetch_city as fc

calls = []

class Fake:
    def __init__(self, obj): self.data = json.dumps(obj).encode()
    def read(self): return self.data
    def __enter__(self): return self
    def __exit__(self, *a): return False

def fake_urlopen(request, timeout=0):
    url = request.full_url
    calls.append((url, request.get_header("User-agent")))
    if "nominatim" in url:
        q = urllib.parse.parse_qs(urllib.parse.urlparse(url).query)["q"][0]
        if q.startswith("Testville") or q.startswith("Otmtown"):
            return Fake([{"lat": "26.9124", "lon": "75.7873", "category": "boundary", "type": "administrative"}])
        if q.startswith("Central Station"):
            return Fake([{"lat": "26.9200", "lon": "75.7900", "category": "railway", "type": "station"}])
        if q.startswith("Grand Mosque"):
            return Fake([{"lat": "26.9300", "lon": "75.8000", "category": "amenity", "type": "place_of_worship"}])
        return Fake([])
    if "opentripmap" in url:
        return Fake([
            {"name": "Old Fort", "rate": "3h", "kinds": "historic,fortifications,castles,interesting_places", "point": {"lon": 75.80, "lat": 26.93}},
            {"name": "Lake Garden", "rate": "2", "kinds": "urban_environment,gardens_and_parks", "point": {"lon": 75.78, "lat": 26.90}},
            {"name": "City Museum", "rate": "2h", "kinds": "cultural,museums", "point": {"lon": 75.79, "lat": 26.91}},
            {"name": "Old Fort", "rate": "1", "kinds": "historic", "point": {"lon": 75.80, "lat": 26.93}},
            {"name": "", "rate": "3", "kinds": "historic", "point": {"lon": 75.80, "lat": 26.93}},
        ])
    if "overpass" in url:
        return Fake({"elements": [
            {"type": "node", "lat": 26.93, "lon": 75.80, "tags": {"name": "Royal Palace", "tourism": "attraction", "wikidata": "Q1", "fee": "yes", "charge": "INR 50"}},
            {"type": "way", "center": {"lat": 26.90, "lon": 75.78}, "tags": {"name": "Hawa Mahal \u0939\u0935\u093e \u092e\u0939\u0932", "historic": "monument", "wikipedia": "en:x"}},
            {"type": "node", "lat": 26.91, "lon": 75.79, "tags": {"name": "\u0939\u093f\u0902\u0926\u0940 \u0928\u093e\u092e"}},
            {"type": "node", "lat": 26.92, "lon": 75.77, "tags": {"name": "Shiva Temple", "amenity": "place_of_worship", "religion": "hindu", "wikidata": "Q2"}},
            {"type": "node", "lat": 26.94, "lon": 75.76, "tags": {"name": "City Viewpoint", "tourism": "viewpoint"}},
        ]})
    raise AssertionError("unexpected url " + url)

urllib.request.urlopen = fake_urlopen
fc.time.sleep = lambda s: None
failed = 0
def expect(ok, what):
    global failed
    print(("ok   " if ok else "FAIL ") + what)
    if not ok: failed += 1

def lines(path): return [l for l in open(path, encoding="utf-8").read().split("\n") if l.strip()]

# 1. Overpass, no key
sys.argv = ["fetch_city.py", "India", "Testville", "--start", "Central Station", "--email", "me@example.com", "--count", "4"]
fc.main()
p = lines("data/India/Testville/places.txt")
expect(int(p[0]) == len(p) - 1, "places.txt first line equals the number of places")
expect(all(len(l.split()) == 10 for l in p[1:]), "every place line has 10 values")
expect(p[1].startswith("Central_Station "), "start point is first")
names = [l.split()[0] for l in p[1:]]
expect("Hawa_Mahal" in names and "Royal_Palace" in names, "non-English letters removed from names")
expect(len(names) == len(set(names)) and len(names) == 5, "4 places plus start, hindi-only name dropped")
expect([l for l in p if l.startswith("Royal_Palace")][0].split()[4] == "50", "ticket read from the charge tag")
expect(all(a and "me@example.com" in a and "Python-urllib" not in a for _, a in calls), "User-Agent names the app and the email")
expect(os.path.exists("data/India/Testville/vehicles.txt"), "vehicles.txt copied from the template")
expect(open("data/index.txt").read().split() == ["2", "India", "Delhi", "India", "Testville"], "city added to index.txt")

# 2. A second run uses saved answers, no new web calls
before = len(calls)
sys.argv = ["fetch_city.py", "India", "Testville", "--start", "Central Station", "--email", "me@example.com", "--count", "4"]
fc.main()
expect(len(calls) == before, "second run uses the cache (no web calls)")
sys.argv = ["fetch_city.py", "India", "Testville", "--start", "Central Station", "--refresh", "--count", "4"]
fc.main()
expect(len(calls) > before, "--refresh asks the services again")

# 3. OpenTripMap with a key
sys.argv = ["fetch_city.py", "India", "Otmtown", "--key", "KEY123", "--count", "5"]
fc.main()
p = lines("data/India/Otmtown/places.txt")
names = [l.split()[0] for l in p[2:]]
expect(p[1].startswith("City_Center "), "default start is the city centre")
expect(names[0] == "Old_Fort" and names.count("Old_Fort") == 1 and "" not in names and len(names) == 3, "ranked by popularity, duplicates and empty names removed")

# 4. Add one place by name
sys.argv = ["fetch_city.py", "India", "Testville", "--add", "Grand Mosque"]
fc.main()
p = lines("data/India/Testville/places.txt")
expect(int(p[0]) == len(p) - 1 and p[-1].startswith("Grand_Mosque "), "--add appends the place and fixes the count")
expect(p[-1].split()[-3] == "9", "the added mosque gets a high spiritual score")

# 5. The C++ program reads the new city and plans a trip
subprocess.run(["g++", "-std=c++17", "main.cpp", "-o", "a"], check=True)
answers = "1\n2\n1\n2\n3\n0\n6\n1500\n3\n0\n"
out = subprocess.run(["./a"], input=answers, capture_output=True, text=True).stdout
expect("Delhi" in out and "Testville" in out, "menu lists the new city")
expect("===== Your plan =====" in out and "Plan finished" in out, "the C++ program made a plan for the fetched city")
print(out[out.index("Places in"):out.index("Places in")+260])
print("\nFAILED" if failed else "\nALL OK")
sys.exit(1 if failed else 0)
