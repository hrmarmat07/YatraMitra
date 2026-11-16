#include "gen.h"

int fails = 0 , total = 0 ;

void expect(bool ok , const string& what){
    total++ ;
    if(!ok){
        fails++ ;
        cout << "FAIL: " << what << "\n";
    }
}

bool isTour(const vector<int>& order , int n){
    if(order.size() != n || order[0] != 0) return false ;
    vector<bool> seen(n , false);
    for(int x : order){
        if(x < 0 || x >= n || seen[x]) return false ;
        seen[x] = true ;
    }
    return true ;
}

int main() {
    vector<Vehicle> vehicles ;
    if (!loadVehicles("data/India/Delhi/vehicles.txt" , vehicles)) return 1 ;
    Weights modes[3] = {FASTEST , CHEAPEST , BALANCED} ;
    const double EPS = 1e-9 ;

    // 1. Dijkstra and Bellman-Ford give the same distances
    for(int seed = 1 ; seed <= 20 ; seed++){
        vector<Place> places = randomPlaces(8 , seed);
        Graph g ;
        buildGraph(g , places , vehicles);
        for(int m = 0 ; m < 3 ; m++){
            applyScore(g , modes[m]);
            PathResult d = dijkstra(g , 0) , b = bellmanFord(g , 0);
            bool same = !b.negCycle ;
            for(int v = 0 ; v < g.n ; v++){
                if(fabs(d.dist[v] - b.dist[v]) > 1e-9) same = false ;
            }
            expect(same , "dijkstra = bellman-ford, seed " + to_string(seed));
        }
    }

    // 2. All the ordering methods agree with each other the way theory says
    for(int seed = 1 ; seed <= 40 ; seed++){
        for(int n = 2 ; n <= 9 ; n++){
            vector<Place> places = randomPlaces(n , seed * 100 + n);
            Graph g ;
            buildGraph(g , places , vehicles);
            vector<int> stops(n);
            for(int i = 0 ; i < n ; i++) stops[i] = i ;
            CostTable t = buildTable(g , stops , modes[seed % 3]);
            TourResult bf = bruteForce(t) , hk = heldKarp(t) , nn = nearestNeighbour(t);
            TourResult two = twoOpt(t , nn) , hy = hybridTour(t);
            string id = " (seed " + to_string(seed) + ", stops " + to_string(n) + ")" ;
            expect(fabs(bf.score - hk.score) < EPS , "brute force = Held-Karp" + id);
            expect(fabs(hy.score - hk.score) < EPS , "hybrid = Held-Karp" + id);
            expect(two.score >= hk.score - EPS , "2-opt not below exact" + id);
            expect(two.score <= nn.score + EPS , "2-opt not worse than nearest neighbour" + id);
            expect(isTour(bf.order , n) && isTour(hk.order , n) && isTour(nn.order , n)
                   && isTour(two.order , n) && isTour(hy.order , n) , "every order is a valid tour" + id);
            expect(fabs(orderScore(t , hy.order) - hy.score) < EPS , "hybrid score matches its order" + id);
        }
    }


    // 2b. Bigger trips: the hybrid still gives the exact answer
    for(int seed = 1 ; seed <= 6 ; seed++){
        for(int n = 10 ; n <= 16 ; n += 2){
            vector<Place> places = randomPlaces(n , seed * 900 + n);
            Graph g ;
            buildGraph(g , places , vehicles);
            vector<int> stops(n);
            for(int i = 0 ; i < n ; i++) stops[i] = i ;
            CostTable t = buildTable(g , stops , modes[seed % 3]);
            TourResult hk = heldKarp(t) , hy = hybridTour(t);
            expect(fabs(hy.score - hk.score) < EPS && isTour(hy.order , n) ,
                   "hybrid = Held-Karp on a big trip (seed " + to_string(seed) + ", stops " + to_string(n) + ")");
        }
    }

    // 3. Place choice: feasible, never better than the exact answer, and the exact
    //    answer agrees with trying every subset by brute force
    int equal = 0 , compared = 0 ;
    for(int seed = 1 ; seed <= 40 ; seed++){
        int n = 4 + seed % 4 ;               // 4 to 7 stops
        vector<Place> places = randomPlaces(n , seed * 7);
        TripRequest req = randomRequest(seed);
        Graph g ;
        buildGraph(g , places , vehicles);
        vector<int> stops(n);
        for(int i = 0 ; i < n ; i++) stops[i] = i ;
        CostTable t = buildTable(g , stops , modes[req.mode]);
        Plan chosen = choosePlan(req , places , stops , t);
        Plan exact = exactBest(req , places , stops , t);
        string id = " (seed " + to_string(seed) + ")" ;

        double bestVal = 0 ;
        for(int mask = 1 ; mask < (1 << (n - 1)) ; mask++){
            vector<int> keep = {0} ;
            for(int i = 1 ; i < n ; i++){
                if(mask & (1 << (i - 1))) keep.push_back(i);
            }
            CostTable s = subTable(t , keep);
            TourResult r = bruteForce(s);
            Plan p = makePlan(req , places , stops , keep , r);
            if(p.feasible && p.value > bestVal) bestVal = p.value ;
        }
        expect(fabs(exact.value - bestVal) < 1e-9 , "exact plan = every-subset brute force" + id);
        if(chosen.feasible){
            expect(chosen.time <= req.hours * 60 + 1e-9 && chosen.cost <= req.budget + 1e-9 , "chosen plan fits the limits" + id);
            expect(chosen.value <= exact.value + 1e-9 , "chosen plan not better than exact" + id);
            {
                bool ok = chosen.order[0] == 0 ;
                vector<bool> seen(n , false);
                for(int x : chosen.order){
                    if(x < 0 || x >= n || seen[x]) ok = false ;
                    else seen[x] = true ;
                }
                expect(ok , "chosen order uses each stop at most once, start first" + id);
            }
        }
        if(exact.value > 0){
            compared++ ;
            if(fabs(chosen.value - exact.value) < 1e-9) equal++ ;
        }
    }
    cout << "Place choice matched the exact value in " << equal << " of " << compared << " trips\n";

    // 4. Edge cases
    {
        vector<Place> places = randomPlaces(3 , 5);
        Graph g ;
        buildGraph(g , places , vehicles);
        vector<int> stops = {0 , 1 , 2} ;
        CostTable t = buildTable(g , stops , FASTEST);
        TripRequest tiny = randomRequest(1) ;
        tiny.hours = 1 ;
        tiny.budget = 0 ;
        Plan p = choosePlan(tiny , places , stops , t);
        expect(p.order.size() >= 1 && (p.feasible || p.order.size() == 1) , "tiny limits give a clear empty plan or a fitting plan");
        vector<int> one = {0} ;
        CostTable t1 = buildTable(g , one , FASTEST);
        expect(heldKarp(t1).order.size() == 1 && hybridTour(t1).order.size() == 1 , "single stop works");
    }


    // 5. Vehicle windows: local vehicles for short trips, intercity vehicles for long trips
    {
        vector<Place> pl = randomPlaces(3 , 1);
        pl[0].lat = 28.60 ; pl[0].lon = 77.20 ;     // start
        pl[1].lat = 28.61 ; pl[1].lon = 77.21 ;     // about 2 km away
        pl[2].lat = 26.90 ; pl[2].lon = 75.80 ;     // about 250 km away
        Vehicle walk = {"Walk" , 5 , 0 , 0 , 1.2 , 0} ;
        Vehicle autoV = {"Auto" , 20 , 30 , 15 , 1.3 , 3 , 0 , 40} ;
        Vehicle bus = {"Bus" , 55 , 100 , 2.2 , 1.25 , 20 , 40 , 1000} ;
        Graph g ;
        buildGraph(g , pl , {walk , autoV , bus});
        bool nearOk = false , farOk = true , nearBus = false ;
        for(Edge e : g.adj[0]){
            if(e.to == 1){
                nearOk = true ;
                if(e.mode == 2) nearBus = true ;
            }
            if(e.to == 2 && e.mode != 2) farOk = false ;     // far trips must use the bus only
        }
        expect(nearOk && !nearBus , "a 2 km trip uses local vehicles, not the intercity bus");
        expect(farOk && !g.adj[0].empty() , "a 250 km trip uses only the intercity bus (no Walk, no Auto)");
        Graph g2 ;
        buildGraph(g2 , pl , {bus});
        int toNear = 0 ;
        for(Edge e : g2.adj[0]){
            if(e.to == 1) toNear++ ;
        }
        expect(toNear == 1 , "when no vehicle fits a pair, all vehicles are used so the graph stays connected");
        PathResult r = dijkstra(g2 , 0);
        expect(r.dist[1] < INF && r.dist[2] < INF , "every place can still be reached");
    }

    cout << total - fails << " of " << total << " checks passed\n";
    return fails ? 1 : 0 ;
}
