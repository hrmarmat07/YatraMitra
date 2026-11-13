#pragma once
#include "select.h"
#include <cstdio>
using namespace std ;

const int START_MIN = 9 * 60 ;   // every plan starts at 09:00

struct Row {
    string time ;
    string title ;
    string detail ;
    bool travel ;
};

string clockText(double minutes){
    int m = (int)(minutes + 0.5) ;
    char buf[16] ;
    snprintf(buf , sizeof(buf) , "%02d:%02d" , (m / 60) % 24 , m % 60);
    return string(buf);
}

string prettyName(string s){
    for(char& c : s){
        if(c == '_') c = ' ' ;
    }
    return s ;
}

string roundText(double x){
    return to_string((int)(x + 0.5));
}

vector<Row> buildRows(const Plan& p , const vector<Place>& places , const vector<int>& stops ,
                      Graph& city , const vector<Vehicle>& vehicles){
    vector<Row> rows ;
    double clock = START_MIN ;
    rows.push_back({clockText(clock) , "Start at " + prettyName(places[stops[0]].name) , "" , false});
    for(int i = 0 ; i + 1 < p.order.size() ; i++){
        int a = stops[p.order[i]] , b = stops[p.order[i + 1]] ;
        PathResult r = dijkstra(city , a , b);
        vector<int> path = getPath(r , b);
        for(int k = 0 ; k + 1 < path.size() ; k++){
            Edge e = bestEdge(city , path[k] , path[k + 1]);
            string mode = e.mode >= 0 ? vehicles[e.mode].name : "Travel" ;
            rows.push_back({clockText(clock) , mode + " to " + prettyName(places[path[k + 1]].name) ,
                            roundText(e.time) + " min, Rs " + roundText(e.cost) , true});
            clock += e.time ;
        }
        const Place& pl = places[b] ;
        rows.push_back({clockText(clock) , "Visit " + prettyName(pl.name) ,
                        roundText(pl.visitMin) + " min, ticket Rs " + roundText(pl.ticket) , false});
        clock += pl.visitMin ;
    }
    rows.push_back({clockText(clock) , "Plan finished" , "" , false});
    return rows ;
}

void printPlan(const Plan& p , const TripRequest& req , const vector<Place>& places ,
               const vector<int>& stops , Graph& city , const vector<Vehicle>& vehicles){
    cout << "\n===== Your plan =====\n";
    if(p.order.size() <= 1){
        cout << "No plan fits your limits. Try more time or more money.\n";
        return ;
    }
    vector<Row> rows = buildRows(p , places , stops , city , vehicles);
    for(Row r : rows){
        cout << r.time << (r.travel ? "   > " : "   * ") << r.title ;
        if(r.detail != "") cout << " (" << r.detail << ")" ;
        cout << "\n";
    }
    cout << "\nTotal time: " << roundText(p.time) << " min of " << roundText(req.hours * 60)
         << ", total cost: Rs " << roundText(p.cost) << " of " << roundText(req.budget)
         << ", places visited: " << p.order.size() - 1 << " of " << req.chosen.size() << "\n";
    for(int c : req.chosen){
        bool used = false ;
        for(int pos : p.order){
            if(pos != 0 && stops[pos] == c) used = true ;
        }
        if(!used){
            cout << "Skipped " << prettyName(places[c].name)
                 << ": it did not fit your time and budget along with the places that match your vibes better.\n";
        }
    }
}

void writeHtml(const string& path , const Plan& p , const TripRequest& req , const vector<Place>& places ,
               const vector<int>& stops , Graph& city , const vector<Vehicle>& vehicles){
    ofstream out(path);
    if(!out){
        cout << "Cannot write " << path << "\n";
        return ;
    }
    out << "<!doctype html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
        << "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
        << "<title>YatraMitra plan</title>\n"
        << "<link href=\"https://fonts.googleapis.com/css2?family=Caveat:wght@700&family=Patrick+Hand&display=swap\" rel=\"stylesheet\">\n"
        << "<style>\n"
        << "body{margin:0;font:19px 'Patrick Hand',cursive,sans-serif;color:#2B2B2B;background:#FFFDF6}\n"
        << "h1,h2{font-family:'Caveat',cursive,sans-serif}\n"
        << ".wrap{max-width:900px;margin:0 auto;padding:24px}\n"
        << ".card{background:#fff;border:3px solid #2B2B2B;border-radius:18px 6px 16px 6px;box-shadow:4px 4px 0 #2B2B2B;padding:16px;margin:16px 0}\n"
        << ".stats{display:flex;gap:16px;flex-wrap:wrap}.stats .card{flex:1;min-width:150px;margin:0}\n"
        << ".big{font:700 38px 'Caveat',cursive,sans-serif}\n"
        << ".row{display:flex;gap:14px;padding:4px 0}.t{width:60px;font-weight:bold}\n"
        << ".tr{color:#4A4A4A;margin-left:74px;font-size:17px}\n"
        << "</style>\n</head>\n<body>\n<div class=\"wrap\">\n";
    out << "<h1>YatraMitra: your day in " << prettyName(req.city) << "</h1>\n";
    if(p.order.size() <= 1){
        out << "<div class=\"card\">No plan fits your limits. Try more time or more money.</div>\n</div>\n</body>\n</html>\n";
        return ;
    }
    out << "<div class=\"stats\">\n"
        << "<div class=\"card\"><div>Total time</div><div class=\"big\">" << roundText(p.time) << " min</div></div>\n"
        << "<div class=\"card\"><div>Total cost</div><div class=\"big\">Rs " << roundText(p.cost) << "</div></div>\n"
        << "<div class=\"card\"><div>Places visited</div><div class=\"big\">" << p.order.size() - 1 << " of " << req.chosen.size() << "</div></div>\n"
        << "</div>\n";
    out << "<div class=\"card\">\n";
    vector<Row> rows = buildRows(p , places , stops , city , vehicles);
    for(Row r : rows){
        if(r.travel){
            out << "<div class=\"tr\">" << r.title << ", " << r.detail << "</div>\n";
        }else{
            out << "<div class=\"row\"><span class=\"t\">" << r.time << "</span><b>" << r.title << "</b>"
                << "<span>" << r.detail << "</span></div>\n";
        }
    }
    out << "</div>\n";

    double minLa = 1e9 , maxLa = -1e9 , minLo = 1e9 , maxLo = -1e9 ;
    for(int pos : p.order){
        const Place& pl = places[stops[pos]] ;
        minLa = min(minLa , pl.lat) ; maxLa = max(maxLa , pl.lat) ;
        minLo = min(minLo , pl.lon) ; maxLo = max(maxLo , pl.lon) ;
    }
    out << "<div class=\"card\"><h2>Route sketch</h2>\n"
        << "<svg viewBox=\"0 0 460 300\" style=\"width:100%;height:auto\" fill=\"none\" stroke=\"#2B2B2B\" stroke-width=\"3\" stroke-linecap=\"round\">\n"
        << "<polyline stroke=\"#FF8A5C\" stroke-dasharray=\"9 9\" points=\"" ;
    vector<double> xs , ys ;
    for(int pos : p.order){
        const Place& pl = places[stops[pos]] ;
        xs.push_back(50 + (pl.lon - minLo) / (maxLo - minLo + 1e-9) * 300);
        ys.push_back(250 - (pl.lat - minLa) / (maxLa - minLa + 1e-9) * 200);
    }
    for(int i = 0 ; i < xs.size() ; i++){
        out << (int)xs[i] << "," << (int)ys[i] << " " ;
    }
    out << "\"/>\n";
    for(int i = 0 ; i < xs.size() ; i++){
        out << "<circle cx=\"" << (int)xs[i] << "\" cy=\"" << (int)ys[i] << "\" r=\"8\" fill=\"" << (i == 0 ? "#FFE066" : "#BFE3FF") << "\"/>\n"
            << "<text x=\"" << (int)xs[i] + 12 << "\" y=\"" << (int)ys[i] - 8 << "\" fill=\"#2B2B2B\" stroke=\"none\" font-size=\"16\">"
            << prettyName(places[stops[p.order[i]]].name) << "</text>\n";
    }
    out << "</svg>\n</div>\n";

    string skipped = "" ;
    for(int c : req.chosen){
        bool used = false ;
        for(int pos : p.order){
            if(pos != 0 && stops[pos] == c) used = true ;
        }
        if(!used) skipped += "<p>Skipped " + prettyName(places[c].name) + ": it did not fit your time and budget along with the places that match your vibes better.</p>\n" ;
    }
    if(skipped != "") out << "<div class=\"card\" style=\"background:#FFF3A8\"><h2>Why this plan?</h2>\n" << skipped << "</div>\n";
    out << "<p>Times and fares are approximate sample values.</p>\n</div>\n</body>\n</html>\n";
}
