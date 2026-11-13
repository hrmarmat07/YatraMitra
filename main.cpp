#include "menu.h"
#include "plan.h"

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
    Plan plan = choosePlan(req , places , stops , t) ;
    printPlan(plan , req , places , stops , city , vehicles) ;
    writeHtml("plan.html" , plan , req , places , stops , city , vehicles) ;
    return 0 ;
}