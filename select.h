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
    return s + 0.1 ;          // small base value, so a place is never worth zero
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

// Knapsack with two limits (time and money). The travel part of each place is
// estimated with the average travel time and cost between the stops.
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
    double unit = max(10.0 , req.budget / 200.0) ;       // money is counted in buckets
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

    vector<int> keep ;
    keep.push_back(0);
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
    for(int p : chosen){
        keep.push_back(p);
    }
    return keep ;
}

// After a plan fits, try to add the skipped places again, best value first.
// A place is kept only if the new trip still fits both limits.
Plan growPlan(const TripRequest& req , const vector<Place>& places , const vector<int>& stops ,
              const CostTable& t , vector<int> keep , Plan best){
    vector<int> skipped ;
    for(int i = 1 ; i < t.n ; i++){
        if(find(keep.begin() , keep.end() , i) == keep.end()) skipped.push_back(i);
    }
    sort(skipped.begin() , skipped.end() , [&](int a , int b){
        return placeValue(places[stops[a]] , req) > placeValue(places[stops[b]] , req);
    });
    for(int add : skipped){
        vector<int> trial = keep ;
        trial.push_back(add);
        sort(trial.begin() + 1 , trial.end());
        CostTable s = subTable(t , trial);
        TourResult r = hybridTour(s);
        Plan p = makePlan(req , places , stops , trial , r);
        if(p.feasible){
            keep = trial ;
            best = p ;
        }
    }
    return best ;
}

// Knapsack picks the places, the hybrid orders them, and the real totals are
// checked. If the trip is still too long or too costly, the place that gives
// the least value for its time is dropped and the order is made again.
Plan choosePlan(const TripRequest& req , const vector<Place>& places ,
                const vector<int>& stops , const CostTable& t){
    vector<int> keep = knapsackPick(req , places , stops , t);
    while(true){
        if(keep.size() <= 1){
            Plan none ;
            none.order = {0} ;
            return none ;
        }
        CostTable s = subTable(t , keep);
        TourResult r = hybridTour(s);
        Plan p = makePlan(req , places , stops , keep , r);
        if(p.feasible) return growPlan(req , places , stops , t , keep , p) ;

        int worst = 1 ;
        double worstRatio = INF ;
        for(int i = 1 ; i < keep.size() ; i++){
            const Place& pl = places[stops[keep[i]]] ;
            double ratio = placeValue(pl , req) / (pl.visitMin + 1) ;
            if(ratio < worstRatio){
                worstRatio = ratio ;
                worst = i ;
            }
        }
        keep.erase(keep.begin() + worst);
    }
}

// Exact answer for small trips: Held-Karp over every subset of places. It remembers
// the time and cost of the best route for each subset, so both limits are checked.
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
