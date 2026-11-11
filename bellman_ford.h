#pragma once
#include "graph.h"
#include <algorithm>
using namespace std ;

const double INF = 1e18 ;

struct PathResult {
    vector<double> dist ;
    vector<int> parent ;
    bool negCycle = false ;
    long long relaxations = 0 ;   // edges checked
    long long updates = 0 ;       // distances actually improved
    long long visited = 0 ;       // nodes taken out of the heap (Dijkstra)
};

PathResult bellmanFord(const Graph& g , int src){
    PathResult r ;
    r.dist.assign(g.n , INF);
    r.parent.assign(g.n , -1);
    r.dist[src] = 0 ;

    for(int i = 1 ; i < g.n ; i++){
        bool changed = false ;
        for(int u = 0 ; u < g.n ; u++){
            if(r.dist[u] == INF) continue ;
            for(Edge e : g.adj[u]){
                r.relaxations++ ;
                if(r.dist[u] + e.w < r.dist[e.to]){
                    r.dist[e.to] = r.dist[u] + e.w ;
                    r.parent[e.to] = u ;
                    r.updates++ ;
                    changed = true ;
                }
            }
        }
        if(!changed) break ;
    }

    for(int u = 0 ; u < g.n ; u++){
        if(r.dist[u] == INF) continue ;
        for(Edge e : g.adj[u]){
            if(r.dist[u] + e.w < r.dist[e.to]){
                r.negCycle = true ;
            }
        }
    }
    return r ;
}

vector<int> getPath(const PathResult& r , int dst){
    vector<int> path ;
    if(r.dist[dst] == INF) return path ;
    for(int v = dst ; v != -1 ; v = r.parent[v]){
        path.push_back(v);
    }
    reverse(path.begin() , path.end());
    return path ;
}