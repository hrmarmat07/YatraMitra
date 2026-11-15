#pragma once
#include "score.h"
using namespace std ;

const int BRUTE_LIMIT = 11 ;   // most stops (start included) that brute force will try

struct CostTable {
    int n = 0 ;
    vector<vector<double>> score , time , cost , dist ;
};

struct TourResult {
    vector<int> order ;       // positions in the stops list, start first
    double score = INF ;
    double time = 0 , cost = 0 , dist = 0 ;
    long long orders = 0 ;    // how many orders were tried
    long long steps = 0 ;     // work done (Held-Karp state moves)
    vector<double> trail ;    // 2-opt: the score at the start and after every improvement
};

CostTable buildTable(Graph& city , const vector<int>& stops , Weights wt){
    applyScore(city , wt);
    CostTable t ;
    int n = stops.size();
    t.n = n ;
    t.score.assign(n , vector<double>(n , 0.0));
    t.time = t.cost = t.dist = t.score ;

    for(int i = 0 ; i < n ; i++){
        PathResult r = dijkstra(city , stops[i]);
        for(int j = 0 ; j < n ; j++){
            if(i == j) continue ;
            t.score[i][j] = r.dist[stops[j]] ;
            vector<int> p = getPath(r , stops[j]);
            routeTotals(city , p , t.dist[i][j] , t.time[i][j] , t.cost[i][j]);
        }
    }
    return t ;
}

void tourTotals(const CostTable& t , TourResult& r , bool back){
    r.time = r.cost = r.dist = 0 ;
    for(int i = 0 ; i + 1 < r.order.size() ; i++){
        r.time += t.time[r.order[i]][r.order[i + 1]] ;
        r.cost += t.cost[r.order[i]][r.order[i + 1]] ;
        r.dist += t.dist[r.order[i]][r.order[i + 1]] ;
    }
    if(back){
        r.time += t.time[r.order.back()][0] ;
        r.cost += t.cost[r.order.back()][0] ;
        r.dist += t.dist[r.order.back()][0] ;
    }
}

TourResult bruteForce(const CostTable& t , bool back = false){
    TourResult best ;
    int n = t.n ;
    if(n > BRUTE_LIMIT){
        cout << "Too many places for brute force (limit " << BRUTE_LIMIT - 1 << ")\n";
        return best ;
    }
    vector<int> order(n);
    for(int i = 0 ; i < n ; i++){
        order[i] = i ;
    }
    do{
        best.orders++ ;
        double s = 0 ;
        for(int i = 0 ; i + 1 < n ; i++){
            s += t.score[order[i]][order[i + 1]] ;
        }
        if(back) s += t.score[order[n - 1]][0] ;
        if(s < best.score){
            best.score = s ;
            best.order = order ;
        }
    }while(next_permutation(order.begin() + 1 , order.end()));
    tourTotals(t , best , back);
    return best ;
}

void printTour(const TourResult& r , const vector<Place>& places , const vector<int>& stops){
    if(r.order.empty()){
        cout << "No tour found\n";
        return ;
    }
    cout << "\nBest order:\n";
    for(int i = 0 ; i < r.order.size() ; i++){
        cout << places[stops[r.order[i]]].name ;
        if(i + 1 < r.order.size()) cout << " -> " ;
    }
    cout << "\nTravel: " << r.time << " min, Rs " << r.cost << ", " << r.dist << " km\n" ;
    cout << "Score: " << r.score ;
    if(r.orders) cout << ", orders tried: " << r.orders ;
    if(r.steps) cout << ", steps: " << r.steps ;
    cout << "\n" ;
}