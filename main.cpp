#include "menu.h"
#include "tsp.h"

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
    TourResult r = bruteForce(t) ;
    printTour(r , places , stops) ;
    return 0 ;
}