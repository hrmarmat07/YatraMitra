#pragma once
#include "heldkarp.h"
using namespace std ;

double orderScore(const CostTable& t , const vector<int>& order , bool back = false){
    double s = 0 ;
    for(int i = 0 ; i + 1 < order.size() ; i++){
        s += t.score[order[i]][order[i + 1]] ;
    }
    if(back) s += t.score[order.back()][0] ;
    return s ;
}

TourResult nearestNeighbour(const CostTable& t , bool back = false){
    TourResult r ;
    int n = t.n ;
    vector<bool> used(n , false);
    r.order.push_back(0);
    used[0] = true ;
    int cur = 0 ;
    for(int k = 1 ; k < n ; k++){
        int pick = -1 ;
        for(int j = 1 ; j < n ; j++){
            if(used[j]) continue ;
            r.steps++ ;
            if(pick == -1 || t.score[cur][j] < t.score[cur][pick]) pick = j ;
        }
        used[pick] = true ;
        r.order.push_back(pick);
        cur = pick ;
    }
    r.score = orderScore(t , r.order , back);
    tourTotals(t , r , back);
    return r ;
}

TourResult twoOpt(const CostTable& t , TourResult start , bool back = false){
    TourResult r = start ;
    int n = t.n ;
    r.steps = 0 ;
    double cur = orderScore(t , r.order , back);
    r.trail.clear();
    r.trail.push_back(cur);
    bool improved = true ;
    while(improved){
        improved = false ;
        for(int i = 1 ; i < n - 1 ; i++){
            for(int j = i + 1 ; j < n ; j++){
                r.steps++ ;
                reverse(r.order.begin() + i , r.order.begin() + j + 1);
                double s = orderScore(t , r.order , back);
                if(s < cur - 1e-12){
                    cur = s ;
                    r.trail.push_back(cur);
                    improved = true ;
                }else{
                    reverse(r.order.begin() + i , r.order.begin() + j + 1);
                }
            }
        }
    }
    r.score = cur ;
    tourTotals(t , r , back);
    return r ;
}