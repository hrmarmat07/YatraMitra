#pragma once
#include "hybrid.h"
#include "menu.h"
using namespace std ;

struct Plan {
    vector<int> order ;       // positions in the stops list, start first
    double value = 0 ;
    double time = 0 ;         // minutes: travel + visits
    double cost = 0 ;         // rupees: travel + tickets
    bool feasible = false ;
};

double placeValue(const Place& p , const TripRequest& req){
    double s = 0 ;
    int k = 0 ;
    for(int v = 0 ; v < 5 ; v++){
        if(req.vibe[v]){
            s += p.vibe[v] ;
            k++ ;
        }
    }
    if(k == 0){
        for(int v = 0 ; v < 5 ; v++){
            s += p.vibe[v] ;
        }
        s /= 5 ;
    }
    return s + 0.1 ;
}

CostTable subTable(const CostTable& t , const vector<int>& keep){
    CostTable s ;
    int n = keep.size();
    s.n = n ;
    s.score.assign(n , vector<double>(n , 0.0));
    s.time = s.cost = s.dist = s.score ;
    for(int i = 0 ; i < n ; i++){
        for(int j = 0 ; j < n ; j++){
            s.score[i][j] = t.score[keep[i]][keep[j]] ;
            s.time[i][j] = t.time[keep[i]][keep[j]] ;
            s.cost[i][j] = t.cost[keep[i]][keep[j]] ;
            s.dist[i][j] = t.dist[keep[i]][keep[j]] ;
        }
    }
    return s ;
}

Plan makePlan(const TripRequest& req , const vector<Place>& places , const vector<int>& stops ,
              const vector<int>& keep , const TourResult& r){
    Plan p ;
    p.time = r.time ;
    p.cost = r.cost ;
    for(int idx : r.order){
        int pos = keep[idx] ;
        p.order.push_back(pos);
        if(pos != 0){
            const Place& pl = places[stops[pos]] ;
            p.time += pl.visitMin ;
            p.cost += pl.ticket ;
            p.value += placeValue(pl , req);
        }
    }
    p.feasible = p.time <= req.hours * 60 + 1e-9 && p.cost <= req.budget + 1e-9 ;
    return p ;
}

vector<int> knapsackPick(const TripRequest& req , const vector<Place>& places ,
                         const vector<int>& stops , const CostTable& t){
    int n = t.n ;
    int m = n - 1 ;
    double sumT = 0 , sumC = 0 ;
    int cnt = 0 ;
    for(int i = 0 ; i < n ; i++){
        for(int j = 0 ; j < n ; j++){
            if(i == j) continue ;
            sumT += t.time[i][j] ;
            sumC += t.cost[i][j] ;
            cnt++ ;
        }
    }
    double avgT = cnt ? sumT / cnt : 0 ;
    double avgC = cnt ? sumC / cnt : 0 ;

    int T = (int)(req.hours * 60) ;
    double unit = max(10.0 , req.budget / 200.0) ;
    int B = (int)(req.budget / unit) ;

    vector<int> wt(m) , wc(m) ;
    vector<double> val(m) ;
    for(int i = 0 ; i < m ; i++){
        const Place& pl = places[stops[i + 1]] ;
        wt[i] = (int)ceil(pl.visitMin + avgT) ;
        wc[i] = (int)ceil((pl.ticket + avgC) / unit) ;
        val[i] = placeValue(pl , req) ;
    }

    vector<vector<double>> dp(T + 1 , vector<double>(B + 1 , 0.0));
    vector<vector<vector<char>>> take(m , vector<vector<char>>(T + 1 , vector<char>(B + 1 , 0)));
    for(int i = 0 ; i < m ; i++){
        for(int c = T ; c >= wt[i] ; c--){
            for(int b = B ; b >= wc[i] ; b--){
                if(dp[c - wt[i]][b - wc[i]] + val[i] > dp[c][b]){
                    dp[c][b] = dp[c - wt[i]][b - wc[i]] + val[i] ;
                    take[i][c][b] = 1 ;
                }
            }
        }
    }

    vector<int> keep = {0} ;
    int c = T , b = B ;
    vector<int> chosen ;
    for(int i = m - 1 ; i >= 0 ; i--){
        if(take[i][c][b]){
            chosen.push_back(i + 1);
            c -= wt[i] ;
            b -= wc[i] ;
        }
    }
    reverse(chosen.begin() , chosen.end());
    for(int p : chosen) keep.push_back(p);
    return keep ;
}

// Try adding skipped places or swapping them with lower-value kept places until nothing improves
Plan growPlan(const TripRequest& req , const vector<Place>& places , const vector<int>& stops ,
              const CostTable& t , vector<int> keep , Plan best){
    bool changed = true ;
    while(changed){
        changed = false ;
        vector<int> skipped ;
        for(int i = 1 ; i < t.n ; i++){
            if(find(keep.begin() , keep.end() , i) == keep.end()) skipped.push_back(i);
        }
        sort(skipped.begin() , skipped.end() , [&](int a , int b){
            return placeValue(places[stops[a]] , req) > placeValue(places[stops[b]] , req);
        });

        // 1. Try adding a skipped place
        for(int add : skipped){
            vector<int> trial = keep ;
            trial.push_back(add);
            sort(trial.begin() + 1 , trial.end());
            Plan p = makePlan(req , places , stops , trial , hybridTour(subTable(t , trial)));
            if(p.feasible){
                keep = trial ;
                best = p ;
                changed = true ;
                break ;
            }
        }
        if(changed) continue ;

        // 2. Try swapping a higher-value skipped place with a lower-value kept place
        for(int add : skipped){
            double addVal = placeValue(places[stops[add]] , req);
            for(int k = 1 ; k < keep.size() ; k++){
                double curVal = placeValue(places[stops[keep[k]]] , req);
                if(addVal <= curVal + 1e-9) continue ;
                vector<int> trial = keep ;
                trial[k] = add ;
                sort(trial.begin() + 1 , trial.end());
                Plan p = makePlan(req , places , stops , trial , hybridTour(subTable(t , trial)));
                if(p.feasible){
                    keep = trial ;
                    best = p ;
                    changed = true ;
                    break ;
                }
            }
            if(changed) break ;
        }
    }
    return best ;
}

Plan choosePlan(const TripRequest& req , const vector<Place>& places ,
                const vector<int>& stops , const CostTable& t){
    vector<int> keep = knapsackPick(req , places , stops , t);
    while(true){
        if(keep.size() <= 1){
            Plan none ;
            none.order = {0} ;
            return none ;
        }
        Plan p = makePlan(req , places , stops , keep , hybridTour(subTable(t , keep)));
        if(p.feasible) return growPlan(req , places , stops , t , keep , p) ;

        bool overBudget = p.cost > req.budget + 1e-9 ;
        int worst = 1 ;
        double worstRatio = INF ;
        for(int i = 1 ; i < keep.size() ; i++){
            const Place& pl = places[stops[keep[i]]] ;
            double penalty = overBudget ? (pl.ticket + 10.0) : (pl.visitMin + 1.0) ;
            double ratio = placeValue(pl , req) / penalty ;
            if(ratio < worstRatio){
                worstRatio = ratio ;
                worst = i ;
            }
        }
        keep.erase(keep.begin() + worst);
    }
}

Plan exactBest(const TripRequest& req , const vector<Place>& places ,
               const vector<int>& stops , const CostTable& t){
    Plan best ;
    best.order = {0} ;
    int n = t.n ;
    if(n > HK_LIMIT || n < 2) return best ;
    int full = 1 << n ;
    vector<double> val(n , 0.0) , vis(n , 0.0) , tick(n , 0.0) ;
    for(int i = 1 ; i < n ; i++){
        const Place& pl = places[stops[i]] ;
        val[i] = placeValue(pl , req) ;
        vis[i] = pl.visitMin ;
        tick[i] = pl.ticket ;
    }
    vector<vector<double>> sc(full , vector<double>(n , INF)) ;
    vector<vector<double>> tm(full , vector<double>(n , 0.0)) ;
    vector<vector<double>> co(full , vector<double>(n , 0.0)) ;
    vector<vector<int>> from(full , vector<int>(n , -1)) ;
    sc[1][0] = 0 ;
    for(int mask = 1 ; mask < full ; mask += 2){
        for(int i = 0 ; i < n ; i++){
            if(!(mask & (1 << i)) || sc[mask][i] == INF) continue ;
            for(int j = 1 ; j < n ; j++){
                if(mask & (1 << j)) continue ;
                int next = mask | (1 << j) ;
                double s = sc[mask][i] + t.score[i][j] ;
                if(s < sc[next][j]){
                    sc[next][j] = s ;
                    tm[next][j] = tm[mask][i] + t.time[i][j] + vis[j] ;
                    co[next][j] = co[mask][i] + t.cost[i][j] + tick[j] ;
                    from[next][j] = i ;
                }
            }
        }
    }
    double bestVal = 0 , bestScore = INF ;
    int bestMask = -1 , bestLast = -1 ;
    for(int mask = 3 ; mask < full ; mask += 2){
        int last = -1 ;
        for(int i = 1 ; i < n ; i++){
            if((mask & (1 << i)) && sc[mask][i] < INF && (last == -1 || sc[mask][i] < sc[mask][last])) last = i ;
        }
        if(last == -1) continue ;
        if(tm[mask][last] > req.hours * 60 + 1e-9 || co[mask][last] > req.budget + 1e-9) continue ;
        double v = 0 ;
        for(int i = 1 ; i < n ; i++){
            if(mask & (1 << i)) v += val[i] ;
        }
        if(v > bestVal + 1e-9 || (fabs(v - bestVal) <= 1e-9 && sc[mask][last] < bestScore)){
            bestVal = v ;
            bestScore = sc[mask][last] ;
            bestMask = mask ;
            bestLast = last ;
        }
    }
    if(bestMask == -1) return best ;
    vector<int> rev ;
    int mask = bestMask ;
    for(int i = bestLast ; i != -1 ; ){
        rev.push_back(i);
        int p = from[mask][i] ;
        mask ^= (1 << i) ;
        i = p ;
    }
    reverse(rev.begin() , rev.end());
    best.order = rev ;
    best.value = bestVal ;
    best.time = tm[bestMask][bestLast] ;
    best.cost = co[bestMask][bestLast] ;
    best.feasible = true ;
    return best ;
}