#pragma once
#include "network.h"
#include "dijkstra.h"
#include <algorithm>
using namespace std ;

struct Weights {
    double wTime ;
    double wCost ;
    double wDist ;
};

const Weights FASTEST  = {1.0 , 0.0 , 0.0} ;
const Weights CHEAPEST = {0.0 , 1.0 , 0.0} ;
const Weights BALANCED = {0.5 , 0.5 , 0.0} ;

void applyScore(Graph& g , Weights wt){
    double maxT = 0 , maxC = 0 , maxD = 0 ;
    for(int u = 0 ; u < g.n ; u++){
        for(Edge e : g.adj[u]){
            maxT = max(maxT , e.time);
            maxC = max(maxC , e.cost);
            maxD = max(maxD , e.dist);
        }
    }
    if(maxT == 0) maxT = 1 ;
    if(maxC == 0) maxC = 1 ;
    if(maxD == 0) maxD = 1 ;

    for(int u = 0 ; u < g.n ; u++){
        for(Edge& e : g.adj[u]){
            e.w = wt.wTime * e.time / maxT
                + wt.wCost * e.cost / maxC
                + wt.wDist * e.dist / maxD ;
        }
    }
}

Edge bestEdge(const Graph& g , int u , int v){
    Edge best = {-1 , INF , 0 , 0 , 0} ;
    for(Edge e : g.adj[u]){
        if(e.to == v && e.w < best.w) best = e ;
    }
    return best ;
}

void routeTotals(const Graph& g , const vector<int>& path , double& dist , double& time , double& cost){
    dist = time = cost = 0 ;
    for(int i = 0 ; i + 1 < path.size() ; i++){
        Edge e = bestEdge(g , path[i] , path[i + 1]);
        dist += e.dist ;
        time += e.time ;
        cost += e.cost ;
    }
}