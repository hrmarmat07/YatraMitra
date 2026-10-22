#include "graph.h"

int main() {
    Graph g ;
    if (!g.loadFile("data/sample.txt")) {
        return 1 ;
    }
    
    cout << "Loaded " << g.n << " nodes, " << g.roadCount() << " roads\n\n" ;
    g.print() ;
    return 0 ;
}