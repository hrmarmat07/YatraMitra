#!/usr/bin/env python3
"""
check_data.py - checks data/index.txt and every city folder it lists.
Run it in the project folder:   python3 check_data.py
It finds wrong counts, bad numbers, duplicate names and unrealistic vehicle setups
before the C++ program reads the files.
"""
import math
import os
import sys

DATA = "data"
problems, warnings = [], []


def bad(msg):
    problems.append(msg)


def warn(msg):
    warnings.append(msg)


def tokens_per_line(path):
    with open(path, encoding="utf-8") as f:
        return [ln.split() for ln in f.read().split("\n") if ln.strip()]


def km(la1, lo1, la2, lo2):
    p = math.pi / 180
    a = math.sin((la2 - la1) * p / 2) ** 2 + math.cos(la1 * p) * math.cos(la2 * p) * math.sin((lo2 - lo1) * p / 2) ** 2
    return 2 * 6371 * math.asin(math.sqrt(a))


def number(x, label, where):
    try:
        return float(x)
    except ValueError:
        bad("%s: '%s' is not a number (%s)" % (where, x, label))
        return None


def check_vehicles(path, where):
    lines = tokens_per_line(path)
    if not lines or len(lines[0]) != 1 or not lines[0][0].isdigit():
        bad(where + ": first line must be the number of vehicles")
        return []
    n = int(lines[0][0])
    if len(lines) - 1 != n:
        bad("%s: first line says %d vehicles but there are %d lines" % (where, n, len(lines) - 1))
    names = []
    for i, t in enumerate(lines[1:], 2):
        if len(t) != 6:
            bad("%s line %d: needs 6 values (name speed base perKm factor wait), found %d" % (where, i, len(t)))
            continue
        names.append(t[0])
        v = [number(x, n_, "%s line %d" % (where, i)) for x, n_ in zip(t[1:], ["speed", "base", "perKm", "factor", "wait"])]
        if None in v:
            continue
        if v[0] <= 0:
            bad("%s line %d: speed must be above 0" % (where, i))
        if v[3] < 1:
            warn("%s line %d: road factor below 1 means roads shorter than a straight line" % (where, i))
        if min(v[1], v[2], v[4]) < 0:
            bad("%s line %d: base fare, fare per km and wait cannot be negative" % (where, i))
    return names


def check_places(path, where):
    lines = tokens_per_line(path)
    if not lines or len(lines[0]) != 1 or not lines[0][0].isdigit():
        bad(where + ": first line must be the number of places")
        return None
    n = int(lines[0][0])
    if len(lines) - 1 != n:
        bad("%s: first line says %d places but there are %d lines" % (where, n, len(lines) - 1))
    if n < 4:
        warn(where + ": fewer than 3 places to choose from")
    if n - 1 > 15:
        warn("%s: %d places to choose from, but one plan can use at most 15" % (where, n - 1))
    seen, pts = set(), []
    for i, t in enumerate(lines[1:], 2):
        if len(t) != 10:
            bad("%s line %d: needs 10 values (name lat lon visit ticket + 5 vibes), found %d" % (where, i, len(t)))
            continue
        name = t[0]
        if name.lower() in seen:
            bad("%s line %d: duplicate name %s" % (where, i, name))
        seen.add(name.lower())
        v = [number(x, "value", "%s line %d" % (where, i)) for x in t[1:]]
        if None in v:
            continue
        la, lo, visit, ticket, vibes = v[0], v[1], v[2], v[3], v[4:]
        if not (-90 <= la <= 90 and -180 <= lo <= 180):
            bad("%s line %d: latitude/longitude out of range for %s" % (where, i, name))
        if visit < 0 or ticket < 0:
            bad("%s line %d: visit time and ticket cannot be negative" % (where, i))
        if any(x < 0 or x > 10 for x in vibes):
            bad("%s line %d: vibe scores must be 0 to 10 (%s)" % (where, i, name))
        if i > 2 and not any(vibes):
            warn("%s line %d: %s has all vibe scores 0" % (where, i, name))
        if i > 2 and visit == 0:
            warn("%s line %d: %s has visit time 0" % (where, i, name))
        for pn, pla, plo in pts:
            if abs(pla - la) < 1e-5 and abs(plo - lo) < 1e-5:
                warn("%s line %d: %s has the same position as %s" % (where, i, name, pn))
        pts.append((name, la, lo))
    return pts


def main():
    index = os.path.join(DATA, "index.txt")
    if not os.path.exists(index):
        sys.exit("Cannot find data/index.txt. Run this in the project folder.")
    parts = open(index).read().split()
    try:
        n = int(parts[0])
        cities = [(parts[1 + 2 * i], parts[2 + 2 * i]) for i in range(n)]
    except (ValueError, IndexError):
        sys.exit("data/index.txt is wrong: first the number of cities, then 'Country City' lines.")
    for country, city in cities:
        folder = os.path.join(DATA, country, city)
        where = "%s/%s" % (country, city)
        pp, vp = os.path.join(folder, "places.txt"), os.path.join(folder, "vehicles.txt")
        if not os.path.exists(pp) or not os.path.exists(vp):
            bad(where + ": places.txt or vehicles.txt is missing")
            continue
        names = check_vehicles(vp, where + "/vehicles.txt")
        pts = check_places(pp, where + "/places.txt")
        far = 0
        if pts:
            far = max(km(pts[0][1], pts[0][2], p[1], p[2]) for p in pts)
            risky = [v for v in names if v in ("Walk", "Auto", "Metro")]
            if far > 100 and risky:
                warn("%s: places up to %.0f km from the start, but vehicles include %s. Local vehicles for long trips give odd plans." % (where, far, ", ".join(risky)))
        print("%-28s %2d places, farthest %6.1f km, vehicles: %s" % (where, len(pts or []) - 1, far, ", ".join(names)))
    for w in warnings:
        print("WARNING:", w)
    for p in problems:
        print("PROBLEM:", p)
    print("\n%d problem(s), %d warning(s)" % (len(problems), len(warnings)))
    sys.exit(1 if problems else 0)


main()
