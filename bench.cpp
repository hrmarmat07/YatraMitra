#include "gen.h"
#include <chrono>

template<class F>
double timeMs(F f , TourResult& out){
    auto a = chrono::steady_clock::now();
    out = f();
    auto b = chrono::steady_clock::now();
    return chrono::duration<double , milli>(b - a).count();
}

struct Sum {
    double ms = 0 , steps = 0 , gap = 0 ;
    int runs = 0 , gaps = 0 ;
};

int main() {
    vector<Vehicle> vehicles ;
    if (!loadVehicles("data/India/Delhi/vehicles.txt" , vehicles)) return 1 ;
    const int TRIALS = 5 ;
    vector<int> sizes = {4,5,6,7,8,9,10,11,12,13,14,15,16,20,30} ;
    string names[5] = {"Brute force","Held-Karp","Nearest neighbour","2-opt","Hybrid"} ;

    ofstream csv("results.csv");
    csv << "stops,method,trials,avg_ms,avg_steps,avg_gap_percent\n" ;
    cout << "Ordering methods (stops include the start)\n" ;

    for(int n : sizes){
        Sum sum[5] ;
        for(int trial = 0 ; trial < TRIALS ; trial++){
            vector<Place> places = randomPlaces(n , 1000 * n + trial);
            Graph city ;
            buildGraph(city , places , vehicles);
            vector<int> stops(n);
            for(int i = 0 ; i < n ; i++) stops[i] = i ;
            CostTable t = buildTable(city , stops , BALANCED);

            TourResult r[5] ;
            bool ran[5] = {n <= BRUTE_LIMIT , n <= HK_LIMIT , true , true , true} ;
            double ms[5] = {0,0,0,0,0} ;
            if(ran[0]) ms[0] = timeMs([&]{ return bruteForce(t) ; } , r[0]);
            if(ran[1]) ms[1] = timeMs([&]{ return heldKarp(t) ; } , r[1]);
            ms[2] = timeMs([&]{ return nearestNeighbour(t) ; } , r[2]);
            ms[3] = timeMs([&]{ return twoOpt(t , nearestNeighbour(t)) ; } , r[3]);
            ms[4] = timeMs([&]{ return hybridTour(t) ; } , r[4]);

            for(int m = 0 ; m < 5 ; m++){
                if(!ran[m]) continue ;
                sum[m].ms += ms[m] ;
                sum[m].steps += r[m].steps + r[m].orders ;
                sum[m].runs++ ;
                if(ran[1] && r[1].score > 0){
                    sum[m].gap += (r[m].score - r[1].score) / r[1].score * 100 ;
                    sum[m].gaps++ ;
                }
            }
        }
        for(int m = 0 ; m < 5 ; m++){
            if(sum[m].runs == 0) continue ;
            csv << n << "," << names[m] << "," << sum[m].runs << "," << sum[m].ms / sum[m].runs
                << "," << sum[m].steps / sum[m].runs << "," ;
            if(sum[m].gaps) csv << sum[m].gap / sum[m].gaps ;
            csv << "\n" ;
        }
        cout << "stops " << n << " done\n" ;
    }

    // How good is the place choice (knapsack + repair + grow) against the exact answer?
    ofstream sel("select.csv");
    sel << "stops,trials,avg_value_percent_of_exact,matched_exact,avg_ms_choose,avg_ms_exact\n" ;
    cout << "Place choice\n" ;
    for(int n = 5 ; n <= 14 ; n++){
        double ratio = 0 , msC = 0 , msE = 0 ;
        int used = 0 , matched = 0 ;
        for(int trial = 0 ; trial < 10 ; trial++){
            vector<Place> places = randomPlaces(n , 5000 * n + trial);
            TripRequest req = randomRequest(n * 31 + trial);
            req.hours = 5 ;
            req.budget = 800 ;
            Graph city ;
            buildGraph(city , places , vehicles);
            vector<int> stops(n);
            for(int i = 0 ; i < n ; i++) stops[i] = i ;
            Weights modes[3] = {FASTEST , CHEAPEST , BALANCED} ;
            CostTable t = buildTable(city , stops , modes[req.mode]);
            auto a = chrono::steady_clock::now();
            Plan c = choosePlan(req , places , stops , t);
            auto b = chrono::steady_clock::now();
            Plan e = exactBest(req , places , stops , t);
            auto d = chrono::steady_clock::now();
            if(e.value <= 0) continue ;
            used++ ;
            ratio += c.value / e.value * 100 ;
            if(fabs(c.value - e.value) < 1e-9) matched++ ;
            msC += chrono::duration<double , milli>(b - a).count();
            msE += chrono::duration<double , milli>(d - b).count();
        }
        if(used == 0) continue ;
        sel << n << "," << used << "," << ratio / used << "," << matched << "," << msC / used << "," << msE / used << "\n" ;
    }
    cout << "Wrote results.csv and select.csv\n" ;
    return 0 ;
}
