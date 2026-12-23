#include "gen.h"
#include <chrono>
#include <cstdlib>
#include <sstream>
using namespace std ;

double sink = 0 ;

template<class F>
double avgMs(F f){
    int runs = 0 ;
    double ms = 0 ;
    auto a = chrono::steady_clock::now();
    do{
        sink += f();
        runs++ ;
        ms = chrono::duration<double , milli>(chrono::steady_clock::now() - a).count();
    }while(ms < 20 && runs < 100000);
    return ms / runs ;
}

struct MethodRow {
    string name , route , note ;
    bool ran = false ;
    double score = 0 , time = 0 , cost = 0 , dist = 0 , ms = 0 , gap = -1 ;
    long long work = 0 ;
};

string routeText(const vector<int>& order , const vector<Place>& places , const vector<int>& stops){
    string s ;
    for(int i = 0 ; i < order.size() ; i++){
        s += prettyName(places[stops[order[i]]].name);
        if(i + 1 < order.size()) s += " > " ;
    }
    return s ;
}

string num(double x , int digits = 2){
    char buf[32] ;
    snprintf(buf , sizeof(buf) , "%.*f" , digits , x);
    return string(buf);
}

// the k cheapest orders and the most expensive one (brute force can show what it tried)
void topOrders(const CostTable& t , int k , vector<pair<double , vector<int>>>& best , double& worst){
    int n = t.n ;
    vector<int> order(n);
    for(int i = 0 ; i < n ; i++) order[i] = i ;
    worst = 0 ;
    do{
        double s = orderScore(t , order);
        worst = max(worst , s);
        if(best.size() < k || s < best.back().first){
            best.push_back({s , order});
            sort(best.begin() , best.end());
            if(best.size() > k) best.pop_back();
        }
    }while(next_permutation(order.begin() + 1 , order.end()));
}

int main(int argc , char** argv) {
    TripRequest req ;
    vector<Place> places ;
    vector<Vehicle> vehicles ;
    Weights modes[3] = {FASTEST , CHEAPEST , BALANCED} ;
    string header ;

    if(argc > 1){
        int n = atoi(argv[1]);
        if(n < 3 || n > HK_LIMIT){
            cout << "Use a number of stops from 3 to " << HK_LIMIT << " (the start counts as one)\n";
            return 1 ;
        }
        if(!loadVehicles("data/India/Delhi/vehicles.txt" , vehicles)) return 1 ;
        unsigned seed = argc > 2 ? atoi(argv[2]) : 2024 ;
        places = randomPlaces(n , seed);
        req = randomRequest(7);
        req.city = "Random city" ;
        req.country = "Random" ;
        req.mode = 2 ;
        req.hours = 4 ;
        req.budget = 600 ;
        for(int k = 0 ; k < 5 ; k++) req.vibe[k] = false ;
        for(int i = 1 ; i < n ; i++) req.chosen.push_back(i);
        header = "Random trip (seed " + to_string(seed) + ")" ;
    }else{
        if(!askRequest(req , places , vehicles)) return 1 ;
        header = prettyName(req.city) + ", " + req.country ;
    }

    Graph city ;
    buildGraph(city , places , vehicles);
    vector<int> stops ;
    stops.push_back(0);
    for(int p : req.chosen) stops.push_back(p);
    int n = stops.size();
    CostTable t = buildTable(city , stops , modes[req.mode]);

    // ---------- run every ordering method on the same places ----------
    const int M = 5 ;
    string names[M] = {"Brute force" , "Held-Karp" , "Nearest neighbour" , "2-opt" , "Hybrid"} ;
    MethodRow rows[M] ;
    TourResult r[M] ;
    bool can[M] = {n <= BRUTE_LIMIT , n <= HK_LIMIT , true , true , true} ;
    TourResult nn = nearestNeighbour(t);
    if(can[0]) r[0] = bruteForce(t);
    if(can[1]) r[1] = heldKarp(t);
    r[2] = nn ;
    r[3] = twoOpt(t , nn);
    r[4] = hybridTour(t);

    double exact = INF ;
    for(int i = 0 ; i < 2 ; i++){
        if(can[i]) exact = min(exact , r[i].score);
    }
    if(exact == INF) exact = r[4].score ;

    for(int i = 0 ; i < M ; i++){
        MethodRow& w = rows[i] ;
        w.name = names[i] ;
        w.ran = can[i] ;
        if(!can[i]){
            w.note = "too many stops for this method" ;
            continue ;
        }
        w.score = r[i].score ;
        w.time = r[i].time ;
        w.cost = r[i].cost ;
        w.dist = r[i].dist ;
        w.work = r[i].orders + r[i].steps ;
        w.route = routeText(r[i].order , places , stops);
        w.gap = exact > 0 ? (r[i].score - exact) / exact * 100 : 0 ;
    }
    if(can[0]) rows[0].ms = avgMs([&]{ return bruteForce(t).score ; });
    if(can[1]) rows[1].ms = avgMs([&]{ return heldKarp(t).score ; });
    rows[2].ms = avgMs([&]{ return nearestNeighbour(t).score ; });
    rows[3].ms = avgMs([&]{ return twoOpt(t , nn).score ; });
    rows[4].ms = avgMs([&]{ return hybridTour(t).score ; });

    // ---------- the plans under the limits ----------
    vector<int> all(n);
    for(int i = 0 ; i < n ; i++) all[i] = i ;
    Plan everything = makePlan(req , places , stops , all , r[4]);
    Plan chosen = choosePlan(req , places , stops , t);
    Plan best = exactBest(req , places , stops , t);
    struct PlanRow { string name ; Plan p ; bool ran ; } plans[3] = {
        {"Visit everything" , everything , true} ,
        {"Our place choice" , chosen , true} ,
        {"Reference answer" , best , n <= HK_LIMIT}
    } ;

    // ---------- terminal: only the output of every algorithm ----------
    cout << "\n" << header << " | " << n - 1 << " places | " << MODES[req.mode]
         << " | limits " << num(req.hours , 1) << " h, Rs " << num(req.budget , 0) << "\n";
    cout << "\nORDERING THE PLACES (travel only)\n";
    for(int i = 0 ; i < M ; i++){
        if(!rows[i].ran){
            printf("%-18s not run (too many stops)\n" , rows[i].name.c_str());
            continue ;
        }
        printf("%-18s %7.1f min | Rs %7.1f | %6.1f km\n" , rows[i].name.c_str() , rows[i].time , rows[i].cost , rows[i].dist);
        cout << "  " << rows[i].route << "\n";
    }
    cout << "\nPLAN UNDER YOUR LIMITS (travel + visits + tickets)\n";
    for(auto& pr : plans){
        if(!pr.ran){
            printf("%-18s not run (too many stops)\n" , pr.name.c_str());
            continue ;
        }
        printf("%-18s %2d places | %7.1f min | Rs %7.1f | %s\n" , pr.name.c_str() , (int)pr.p.order.size() - 1 , pr.p.time , pr.p.cost ,
               pr.p.feasible ? "fits" : "does not fit");
        cout << "  " << routeText(pr.p.order , places , stops) << "\n";
    }
    cout << "\nFull comparison, tables and explanations: compare_report.html\n";

    // ---------- report file: tables, how each method got there, verdict ----------
    ostringstream trace ;
    if(can[0] && n <= 10){
        vector<pair<double , vector<int>>> top ;
        double worst ;
        topOrders(t , 3 , top , worst);
        trace << "<p><b>Brute force</b> tried all " << r[0].orders << " orders. The 3 best:</p>\n<ul>\n";
        for(auto& b : top) trace << "<li>" << num(b.first , 4) << ": " << routeText(b.second , places , stops) << "</li>\n";
        trace << "</ul>\n<p>The worst order scores " << num(worst , 4) << ", which is " << num((worst - exact) / exact * 100 , 0) << " % worse than the best.</p>\n";
    }else if(can[0]){
        trace << "<p><b>Brute force</b> tried all " << r[0].orders << " orders.</p>\n";
    }
    if(can[1]) trace << "<p><b>Held-Karp</b> remembered the best partial trip for every group of places, so it never repeated work: "
                     << r[1].steps << " state moves" << (can[0] ? " instead of " + to_string(r[0].orders) + " orders" : string("")) << ".</p>\n";
    trace << "<p><b>Nearest neighbour</b> went to the closest unvisited place every time, so it never looked ahead. It used " << r[2].steps << " comparisons.</p>\n";
    trace << "<p><b>2-opt</b> started from that trip (score " << num(r[3].trail.front() , 4) << ")";
    if(r[3].trail.size() > 1){
        trace << " and improved it " << r[3].trail.size() - 1 << " time(s): " ;
        for(int i = 0 ; i < r[3].trail.size() ; i++){
            trace << num(r[3].trail[i] , 4) << (i + 1 < r[3].trail.size() ? " &gt; " : "") ;
        }
        trace << ".</p>\n";
    }else{
        trace << " and found nothing to improve.</p>\n";
    }
    if(n <= 2){
        trace << "<p><b>Hybrid</b>: only one place, nothing to order.</p>\n";
    }else if(n <= BNB_LIMIT){
        trace << "<p><b>Hybrid</b> used the 2-opt trip (score " << num(r[3].score , 4) << ") as an upper limit for branch and bound. It looked at "
              << r[4].orders << " partial trips" << (can[0] ? " instead of " + to_string(r[0].orders) + " full orders" : string(""))
              << (r[4].score < r[3].score - 1e-12 ? " and found a better trip than 2-opt.</p>\n" : " and confirmed that the 2-opt trip is the best.</p>\n");
    }else if(n <= HK_LIMIT){
        trace << "<p><b>Hybrid</b> has " << n << " stops, above " << BNB_LIMIT << ", so it switched to Held-Karp, whose worst case is steady.</p>\n";
    }else{
        trace << "<p><b>Hybrid</b> has more than " << HK_LIMIT << " stops, so it returned the 2-opt trip (approximate).</p>\n";
    }

    string found ;
    for(int i = 0 ; i < M ; i++){
        if(rows[i].ran && rows[i].gap < 1e-7) found += (found == "" ? "" : ", ") + rows[i].name ;
    }
    int fast = -1 ;
    for(int i : {0 , 1 , 4}){
        if(rows[i].ran && rows[i].gap < 1e-7 && (fast == -1 || rows[i].ms < rows[fast].ms)) fast = i ;
    }
    ostringstream verdict ;
    verdict << "<p>Best score: " << num(exact , 4) << ", found by " << found << ".</p>\n";
    if(fast != -1){
        verdict << "<p>Fastest method that is guaranteed to give the exact answer: " << rows[fast].name << " (" << num(rows[fast].ms , 4) << " ms).";
        if(fast == 4){
            if(rows[0].ran) verdict << " It is " << num(rows[0].ms / rows[4].ms , 1) << " times faster than brute force." ;
            if(rows[1].ran && n != 2) verdict << " It is " << num(rows[1].ms / rows[4].ms , 1) << " times faster than Held-Karp." ;
        }
        verdict << "</p>\n";
    }
    verdict << "<p>Nearest neighbour is " << num(rows[2].gap , 2) << " % worse than the best. 2-opt is " << num(rows[3].gap , 2) << " % worse.</p>\n";
    if(n < 8) verdict << "<p>With so few places all methods are almost instant. A bigger trip (for example <code>./compare 12 2</code>) shows the real difference.</p>\n";

    ofstream out("compare_report.html");
    double maxMs = 0 , maxGap = 0 ;
    for(int i = 0 ; i < M ; i++){
        if(rows[i].ran){
            maxMs = max(maxMs , rows[i].ms);
            maxGap = max(maxGap , rows[i].gap);
        }
    }
    out << "<!doctype html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
        << "<title>YatraMitra: algorithm comparison</title>\n<style>\n"
        << "body{margin:0;font:18px Georgia,serif;color:#222;background:#FFFDF6}.wrap{max-width:960px;margin:0 auto;padding:24px}\n"
        << "table{border-collapse:collapse;width:100%;margin:12px 0}th,td{border:2px solid #222;padding:6px 10px;text-align:left}\n"
        << "th{background:#FFE066}.bar{height:16px;background:#6C47FF;border-radius:4px}.bar2{height:16px;background:#FF8A5C;border-radius:4px}\n"
        << ".card{background:#fff;border:3px solid #222;border-radius:12px;padding:12px 16px;margin:16px 0}.small{color:#555;font-size:15px}\n"
        << "</style>\n</head>\n<body>\n<div class=\"wrap\">\n<h1>Comparing the algorithms</h1>\n"
        << "<p>" << header << ". " << (n - 1) << " places, " << MODES[req.mode] << " mode, limits " << num(req.hours , 1) << " hours and Rs " << num(req.budget , 0)
        << ". All methods got the same places and the same cost table.</p>\n"
        << "<h2>1. Ordering the same places</h2>\n"
        << "<table>\n<tr><th>Method</th><th>Score</th><th>Time (min)</th><th>Cost (Rs)</th><th>Km</th><th>Work</th><th>Run time</th><th>Gap from best</th></tr>\n";
    for(int i = 0 ; i < M ; i++){
        MethodRow& w = rows[i] ;
        if(!w.ran){
            out << "<tr><td>" << w.name << "</td><td colspan=\"7\">" << w.note << "</td></tr>\n";
            continue ;
        }
        out << "<tr><td>" << w.name << "</td><td>" << num(w.score , 4) << "</td><td>" << num(w.time , 1) << "</td><td>" << num(w.cost , 1)
            << "</td><td>" << num(w.dist , 1) << "</td><td>" << w.work << "</td><td>" << num(w.ms , 4) << " ms<div class=\"bar\" style=\"width:" << (maxMs > 0 ? (int)(w.ms / maxMs * 100) : 0) << "%\"></div></td>"
            << "<td>" << num(w.gap , 2) << " %<div class=\"bar2\" style=\"width:" << (maxGap > 0 ? (int)(w.gap / maxGap * 100) : 0) << "%\"></div></td></tr>\n";
    }
    out << "</table>\n<p class=\"small\">Work: orders tried, or state moves and comparisons. Gap: how much worse than the best score.</p>\n"
        << "<div class=\"card\"><h2>Routes</h2>\n";
    for(int i = 0 ; i < M ; i++){
        if(rows[i].ran) out << "<p><b>" << rows[i].name << ":</b> " << rows[i].route << "</p>\n";
    }
    out << "</div>\n<div class=\"card\"><h2>How each method got there</h2>\n" << trace.str() << "</div>\n"
        << "<div class=\"card\"><h2>Verdict</h2>\n" << verdict.str() << "</div>\n"
        << "<h2>2. Choosing places under the limits</h2>\n"
        << "<table>\n<tr><th>Plan</th><th>Places</th><th>Value</th><th>Time (min)</th><th>Cost (Rs)</th><th>Fits?</th></tr>\n";
    for(auto& pr : plans){
        if(!pr.ran){
            out << "<tr><td>" << pr.name << "</td><td colspan=\"5\">too many stops for the exact method</td></tr>\n";
            continue ;
        }
        out << "<tr><td>" << pr.name << "</td><td>" << (int)pr.p.order.size() - 1 << "</td><td>" << num(pr.p.value , 1) << "</td><td>" << num(pr.p.time , 1)
            << "</td><td>" << num(pr.p.cost , 1) << "</td><td>" << (pr.p.feasible ? "yes" : "no") << "</td></tr>\n";
    }
    out << "</table>\n";
    for(auto& pr : plans){
        if(pr.ran) out << "<p><b>" << pr.name << ":</b> " << routeText(pr.p.order , places , stops) << "</p>\n";
    }
    if(plans[2].ran && best.value > 0){
        out << "<p>Our place choice reaches " << num(chosen.value / best.value * 100 , 1) << " % of the reference value.</p>\n";
    }
    if(!everything.feasible){
        out << "<p>Visiting everything would need " << num(everything.time , 0) << " min and Rs " << num(everything.cost , 0)
            << ", more than the limits, so places must be dropped.</p>\n";
    }
    out << "<p class=\"small\">Times and fares are approximate sample values. Run times are averages over repeated runs on this computer.</p>\n"
        << "</div>\n</body>\n</html>\n";
    return 0 ;
}