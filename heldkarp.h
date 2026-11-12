#pragma once
#include "tsp.h"
using namespace std ;

const int HK_LIMIT = 16 ;   // most stops (start included) for Held-Karp

TourResult heldKarp(const CostTable& t , bool back = false){
    TourResult best ;
    int n = t.n ;
    if(n > HK_LIMIT){
        cout << "Too many places for Held-Karp (limit " << HK_LIMIT - 1 << ")\n";
        return best ;
    }
    if(n == 1){
        best.order = {0} ;
        best.score = 0 ;
        tourTotals(t , best , back);
        return best ;
    }

    int full = 1 << n ;
    vector<vector<double>> dp(full , vector<double>(n , INF));
    vector<vector<int>> from(full , vector<int>(n , -1));
    dp[1][0] = 0 ;                       // only the start visited, standing at the start

    for(int mask = 1 ; mask < full ; mask += 2){      // odd masks: the start is always inside
        for(int i = 0 ; i < n ; i++){
            if(!(mask & (1 << i))) continue ;
            if(dp[mask][i] == INF) continue ;
            for(int j = 1 ; j < n ; j++){
                if(mask & (1 << j)) continue ;        // j already visited
                int next = mask | (1 << j) ;
                best.steps++ ;
                double s = dp[mask][i] + t.score[i][j] ;
                if(s < dp[next][j]){
                    dp[next][j] = s ;
                    from[next][j] = i ;
                }
            }
        }
    }

    int last = -1 ;
    best.score = INF ;
    for(int i = 1 ; i < n ; i++){
        double s = dp[full - 1][i] ;
        if(back) s += t.score[i][0] ;
        if(s < best.score){
            best.score = s ;
            last = i ;
        }
    }

    vector<int> rev ;
    int mask = full - 1 ;
    for(int i = last ; i != -1 ; ){
        rev.push_back(i);
        int p = from[mask][i] ;
        mask ^= (1 << i) ;
        i = p ;
    }
    reverse(rev.begin() , rev.end());
    best.order = rev ;
    tourTotals(t , best , back);
    return best ;
}