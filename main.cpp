#include "dijkstra.h"
#include "trip.h"
#include "network.h"
#include "score.h"


int main() {
    Graph g ;
    if (!g.loadFile("data/sample.txt")) {
        return 1 ;
    }

    cout << "Loaded " << g.n << " nodes, " << g.roadCount() << " roads\n\n" ;
    g.print() ;

    int src = 0 , dst = 2 ;

    PathResult b = bellmanFord(g , src) ;
    PathResult d = dijkstra(g , src , dst) ;

    cout << "\nBellman-Ford: " << b.dist[dst] << " km"
         << " | relaxations: " << b.relaxations << "\n" ;
    cout << "Dijkstra    : " << d.dist[dst] << " km"
         << " | relaxations: " << d.relaxations
         << ", visited: " << d.visited << "\n" ;

    vector<int> path = getPath(d , dst) ;
    for (int i = 0 ; i < path.size() ; i++) {
        cout << g.name[path[i]] ;
        if (i + 1 < path.size()) cout << " -> " ;
    }
    cout << "\n" ;

    Graph t ;
    t.init(3) ;
    t.name = {"Rajiv Chowk","India Gate","Red Fort"} ;
    t.addEdge(0,1,3.9,15,40) ;     // km, minutes, rupees
    t.addEdge(1,2,6.2,25,120) ;
    cout << "\nThree-weight test:\n" ;
    t.printDetails() ;

    vector<Place> places ;
    vector<Vehicle> vehicles ;
    if (!loadPlaces("data/places.txt" , places) || !loadVehicles("data/vehicles.txt" , vehicles)) {
        return 1 ;
    }
    cout << "\nPlaces: " << places.size() << ", vehicles: " << vehicles.size() << "\n" ;
    for (Place p : places) {
        cout << p.name << " (" << p.lat << ", " << p.lon << ") visit " << p.visitMin << " min\n" ;
    }
    for (Vehicle v : vehicles) {
        cout << v.name << ": " << v.speed << " km/h, base Rs " << v.base << " + Rs " << v.perKm << "/km\n" ;
    }

        Graph city ;
    buildGraph(city , places , vehicles) ;
    cout << "\nDelhi graph: " << city.n << " places, " << city.roadCount() << " travel options\n" ;
    for (Edge e : city.adj[1]) {
        if (e.to == 2) {
            cout << "India_Gate -> Red_Fort: " << e.dist << " km, " << e.time << " min, Rs " << e.cost << "\n" ;
        }
    }

        Weights modes[3] = {FASTEST , CHEAPEST , BALANCED} ;
    string modeName[3] = {"Fastest" , "Cheapest" , "Balanced"} ;
    cout << "\nISKCON_Temple -> Lotus_Temple:\n" ;
    for (int m = 0 ; m < 3 ; m++) {
        applyScore(city , modes[m]) ;
        PathResult r = dijkstra(city , 5 , 4) ;
        vector<int> p = getPath(r , 4) ;
        double dist , time , cost ;
        routeTotals(city , p , dist , time , cost) ;
        cout << modeName[m] << ": " << time << " min, Rs " << cost
             << ", " << dist << " km, stops: " << p.size() << "\n" ;
    }
    return 0 ;
}