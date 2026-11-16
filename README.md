# YatraMitra (ZigZag_Route)

A C++ trip planner for the DAA lab. The user picks a country, a city and some places,
then enters a time limit, a budget, a priority (fastest, cheapest or balanced) and
vibes. The program chooses the places that fit, finds the best order, and prints a
timeline. It also writes `plan.html`.

Times, fares, ticket prices and vibe scores are approximate sample values. The
algorithms are the main result of the project, not the data.

## Folder layout

```
ZigZag_Route/
  main.cpp            the program (menu, plan, plan.html)
  check.cpp           automatic correctness checks
  compare.cpp         runs every algorithm on one trip; terminal shows the results, compare_report.html holds the comparison
  bench.cpp           benchmark (makes results.csv and select.csv)
  tests.cpp           old step-by-step tests from the first phases
  graph.h             graph, edges with distance, time, cost and vehicle
  bellman_ford.h      Bellman-Ford
  dijkstra.h          Dijkstra with a min-heap
  trip.h              Place and Vehicle, file loading
  network.h           builds the graph from places and vehicles
  score.h             combined score (fastest, cheapest, balanced)
  menu.h              menu and the trip request
  tsp.h               cost table and brute force
  heldkarp.h          Held-Karp (exact)
  fast.h              nearest neighbour and 2-opt
  hybrid.h            hybrid ordering (branch and bound with the 2-opt limit)
  select.h            place choice (knapsack, repair, grow) and the exact check
  plan.h              timeline and plan.html
  gen.h               random trips for check.cpp and bench.cpp
  server.cpp          local web server: uses the same planner code and serves web/
  httplib.h           the web server library (cpp-httplib, MIT license)
  web/                the web pages: index.html (structure), style.css (look), app.js (behaviour), img/ (optional photos)
  fetch_city.py       fills the data folder for any city from free map services
  test_fetch.py       tests fetch_city.py with fake service answers
  plot.py             draws graphs from results.csv and select.csv
  data/
    index.txt         list of countries and cities
    India/Delhi/
      places.txt      start point first, then the places
      vehicles.txt    speeds and fares
    cache/            saved answers of the web services (works offline)
  docs/               synopsis, case study, report
```

## Build and run

```
g++ -std=c++17 main.cpp -o a && ./a
g++ -std=c++17 check.cpp -o check && ./check
g++ -std=c++17 -O2 bench.cpp -o bench && ./bench && python3 plot.py
g++ -std=c++17 -O2 compare.cpp -o compare && ./compare 12 2
```

`./compare` alone uses the menu and your real city. `./compare 12 2` makes a random trip with
12 stops (the start counts as one, from 3 to 16) and seed 2. Try other seeds to get other trips.
It prints only the route and totals of each algorithm, and writes everything else (tables, how each method got there, verdict) to `compare_report.html`.

Run everything from the project folder, so the `data/` paths work.
Web version (browser):
```
g++ -std=c++17 -O2 -pthread server.cpp -o server && ./server
```
Then open http://127.0.0.1:8080 in your browser. To show a photo on a place card, put it in
`web/img/` named like the place, for example `web/img/India_Gate.jpg` (without a photo, a drawn scene is shown). Stop it with Ctrl+C. Run it from the project folder.

`plot.py` needs matplotlib. On Fedora: `sudo dnf install python3-matplotlib`.

## Data files

`data/index.txt`: first line is the number of cities, then one line per city: `Country City`.

`places.txt`: first line is the number of places. Place 0 is the start point. Each line:
`name latitude longitude visit_minutes ticket history photo spiritual food chill`
(vibe scores from 0 to 10, no spaces in names).

`vehicles.txt`: first line is the number of vehicles. Each line:
`name speed_kmph base_fare fare_per_km road_factor wait_minutes`

Never put comments inside the data files.

## Get data for a city

```
python3 fetch_city.py India Delhi --start "Rajiv Chowk" --email your_email@example.com
python3 fetch_city.py India Delhi --add "Akshardham Temple" --email your_email@example.com
```

It uses OpenStreetMap services (Nominatim and Overpass), or OpenTripMap if you give
`--key`. Keep the OpenStreetMap attribution in the report. Visit times, tickets and vibe
scores are guesses from the place type, so check them.

## Method in short

1. Dijkstra builds a table of the best score between every pair of chosen places.
2. A knapsack with two limits (time and money) picks the places by vibe value.
3. The hybrid orders them: nearest neighbour, then 2-opt, then branch and bound with
   the 2-opt cost as the upper limit. Up to 13 stops it uses branch and bound, for 14
   to 16 stops Held-Karp, and above 16 stops the 2-opt answer.
4. The real totals are checked. If the trip is too long or too costly, the place with the
   least value for its time is dropped and the order is made again. Then the plan is
   improved: a skipped place is added if it fits, or swapped in for a kept place with a
   lower value, until nothing changes.
