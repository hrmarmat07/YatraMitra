#include "menu.h"
#include "fast.h"

int main() {
    TripRequest req ;
    vector<Place> places ;
    vector<Vehicle> vehicles ;
    if (!askRequest(req , places , vehicles)) {
        return 1 ;
    }
    printRequest(req , places) ;

    Graph city ;
    buildGraph(city , places , vehicles) ;

    Weights modes[3] = {FASTEST , CHEAPEST , BALANCED} ;
    vector<int> stops ;
    stops.push_back(0) ;
    for (int p : req.chosen) {
        stops.push_back(p) ;
    }

    CostTable t = buildTable(city , stops , modes[req.mode]) ;

    cout << "\nHeld-Karp (exact)" ;
    TourResult h = heldKarp(t) ;
    printTour(h , places , stops) ;

    cout << "\nNearest neighbour" ;
    TourResult nn = nearestNeighbour(t) ;
    printTour(nn , places , stops) ;

    cout << "\n2-opt after nearest neighbour" ;
    TourResult two = twoOpt(t , nn) ;
    printTour(two , places , stops) ;

    if (h.score > 0) {
        cout << "\nGap from exact: nearest neighbour "
             << (nn.score - h.score) / h.score * 100 << " %, 2-opt "
             << (two.score - h.score) / h.score * 100 << " %\n" ;
    }
    return 0 ;
}