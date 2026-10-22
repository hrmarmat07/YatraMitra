#include "bellman_ford.h"

int main() {
    Graph g ;
    if (!g.loadFile("data/sample.txt")) {
        return 1 ;
    }

    cout << "Loaded " << g.n << " nodes, " << g.roadCount() << " roads\n\n" ;
    g.print() ;

    int src = 0 , dst = 2 ;
    PathResult r = bellmanFord(g , src) ;
    if (r.negCycle) {
        cout << "Negative cycle found\n" ;
        return 0 ;
    }

    cout << "\nShortest " << g.name[src] << " -> " << g.name[dst]
         << " = " << r.dist[dst] << " km\n" ;
    vector<int> path = getPath(r , dst) ;
    for (int i = 0 ; i < path.size() ; i++) {
        cout << g.name[path[i]] ;
        if (i + 1 < path.size()) cout << " -> " ;
    }
    cout << "\nRelaxations: " << r.relaxations << ", updates: " << r.updates << "\n" ;
    return 0 ;
}