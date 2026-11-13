#pragma once
#include "fast.h"
using namespace std ;

const int BNB_LIMIT = 13 ;   // up to this many stops: branch and bound (measured faster than Held-Karp)

struct BnB {
    const CostTable* t ;
    int n ;
    double best ;            // upper limit: the best trip found so far
    vector<double> minIn ;   // cheapest road into each stop
    vector<int> bestOrder , cur ;
    vector<bool> used ;
    long long nodes = 0 ;    // partial trips looked at
};

void bnbSearch(BnB& b , double soFar , double remain){
    b.nodes++ ;
    int left = b.n - b.cur.size() ;
    if(left == 0){
        if(soFar < b.best - 1e-12){
            b.best = soFar ;
            b.bestOrder = b.cur ;
        }
        return ;
    }
    for(int j = 1 ; j < b.n ; j++){
        if(b.used[j]) continue ;
        double s = soFar + b.t->score[b.cur.back()][j] ;
        double rest = remain - b.minIn[j] ;      // every stop still to visit needs one road into it
        if(s + rest >= b.best - 1e-12) continue ;   // cannot beat the limit
        b.used[j] = true ;
        b.cur.push_back(j) ;
        bnbSearch(b , s , rest) ;
        b.cur.pop_back() ;
        b.used[j] = false ;
    }
}

TourResult hybridTour(const CostTable& t){
    TourResult nn = nearestNeighbour(t) ;
    TourResult r = twoOpt(t , nn) ;
    if(t.n <= 2) return r ;
    if(t.n > BNB_LIMIT){
        if(t.n <= HK_LIMIT) return heldKarp(t) ;   // 14 to 16 stops: Held-Karp, steady worst case
        return r ;                                  // more than 16 stops: 2-opt answer
    }

    BnB b ;
    b.t = &t ;
    b.n = t.n ;
    b.best = r.score ;
    b.bestOrder = r.order ;
    b.minIn.assign(t.n , INF);
    double remain = 0 ;
    for(int j = 1 ; j < t.n ; j++){
        for(int i = 0 ; i < t.n ; i++){
            if(i != j) b.minIn[j] = min(b.minIn[j] , t.score[i][j]);
        }
        remain += b.minIn[j] ;
    }
    b.cur.push_back(0);
    b.used.assign(t.n , false);
    b.used[0] = true ;
    bnbSearch(b , 0.0 , remain);

    r.order = b.bestOrder ;
    r.score = b.best ;
    r.orders = b.nodes ;
    tourTotals(t , r , false);
    return r ;
}
