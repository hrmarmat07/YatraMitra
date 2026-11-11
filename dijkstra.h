#pragma once
#include "bellman_ford.h"
#include <queue>
using namespace std ;

PathResult dijkstra(const Graph& g , int src , int dst = -1){
    PathResult r ;
    r.dist.assign(g.n , INF);
    r.parent.assign(g.n , -1);
    r.dist[src] = 0 ;

    priority_queue<pair<double,int> , vector<pair<double,int>> , greater<pair<double,int>>> pq ;
    pq.push({0.0 , src});

    while(!pq.empty()){
        pair<double,int> top = pq.top();
        pq.pop();
        double d = top.first ;
        int u = top.second ;

        if(d > r.dist[u]) continue ;
        r.visited++ ;
        if(u == dst) break ;

        for(Edge e : g.adj[u]){
            r.relaxations++ ;
            if(r.dist[u] + e.w < r.dist[e.to]){
                r.dist[e.to] = r.dist[u] + e.w ;
                r.parent[e.to] = u ;
                r.updates++ ;
                pq.push({r.dist[e.to] , e.to});
            }
        }
    }
    return r ;
}