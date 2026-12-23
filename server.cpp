#include "httplib.h"
#include "plan.h"
#include <cstdlib>
#include <sstream>
using namespace std ;

string q(const string& s){
    string o = "\"" ;
    for(unsigned char c : s){
        if(c == '"' || c == '\\') o += '\\' ;
        if(c == '\n') o += "\\n" ;
        else if(c == '\r') o += "\\r" ;
        else if(c == '\t') o += "\\t" ;
        else if(c >= 32) o += c ;
    }
    return o + "\"" ;
}

string d(double x , int k = 1){
    char b[32] ;
    snprintf(b , sizeof(b) , "%.*f" , k , x);
    return string(b);
}

vector<string> split(const string& s , char c){
    vector<string> v ;
    stringstream ss(s);
    string x ;
    while(getline(ss , x , c)){
        if(!x.empty()) v.push_back(x);
    }
    return v ;
}

double number(const string& s , double lo , double hi , double def){
    char* end = nullptr ;
    double x = strtod(s.c_str() , &end);
    if(s.empty() || end == s.c_str() || x < lo || x > hi) return def ;
    return x ;
}

void fail(httplib::Response& rs , const string& msg){
    rs.status = 400 ;
    rs.set_content("{\"ok\":false,\"error\":" + q(msg) + "}" , "application/json");
}

bool loadCity(const httplib::Request& rq , vector<Place>& places , vector<Vehicle>& vehicles , string& err){
    string country = rq.get_param_value("country") , city = rq.get_param_value("city") ;
    vector<string> c , t ;
    bool known = false ;
    if(loadIndex("data/index.txt" , c , t)){
        for(int i = 0 ; i < c.size() ; i++){
            if(c[i] == country && t[i] == city) known = true ;
        }
    }
    if(!known){
        err = "Unknown city" ;
        return false ;
    }
    string f = "data/" + country + "/" + city + "/" ;
    if(!loadPlaces(f + "places.txt" , places) || !loadVehicles(f + "vehicles.txt" , vehicles)){
        err = "Could not read the data of this city" ;
        return false ;
    }
    return true ;
}

int main() {
    httplib::Server svr ;

    svr.Get("/api/cities" , [](const httplib::Request& , httplib::Response& rs){
        vector<string> c , t ;
        string out = "{\"ok\":true,\"cities\":[" ;
        if(loadIndex("data/index.txt" , c , t)){
            for(int i = 0 ; i < c.size() ; i++){
                out += string(i ? "," : "") + "{\"country\":" + q(c[i]) + ",\"city\":" + q(t[i]) + "}" ;
            }
        }
        rs.set_content(out + "]}" , "application/json");
    });

    svr.Get("/api/places" , [](const httplib::Request& rq , httplib::Response& rs){
        vector<Place> places ;
        vector<Vehicle> vehicles ;
        string err ;
        if(!loadCity(rq , places , vehicles , err)){
            fail(rs , err);
            return ;
        }
        string out = "{\"ok\":true,\"places\":[" ;
        for(int i = 0 ; i < places.size() ; i++){
            Place& p = places[i] ;
            out += string(i ? "," : "") + "{\"id\":" + to_string(i) + ",\"key\":" + q(p.name) + ",\"name\":" + q(prettyName(p.name))
                 + ",\"lat\":" + d(p.lat , 6) + ",\"lon\":" + d(p.lon , 6) + ",\"visit\":" + d(p.visitMin , 0)
                 + ",\"ticket\":" + d(p.ticket , 0) + ",\"vibes\":[" ;
            for(int k = 0 ; k < 5 ; k++){
                out += string(k ? "," : "") + d(p.vibe[k] , 0) ;
            }
            out += "]}" ;
        }
        rs.set_content(out + "]}" , "application/json");
    });

    svr.Post("/api/plan" , [](const httplib::Request& rq , httplib::Response& rs){
        try{
            vector<Place> places ;
            vector<Vehicle> vehicles ;
            string err ;
            if(!loadCity(rq , places , vehicles , err)){
                fail(rs , err);
                return ;
            }
            // live trip: the user's current position replaces the city start point
            double lat = number(rq.get_param_value("lat") , -90 , 90 , 999);
            double lon = number(rq.get_param_value("lon") , -180 , 180 , 999);
            bool live = lat != 999 && lon != 999 ;
            if(live){
                if(Graph::haversineKm(lat , lon , places[0].lat , places[0].lon) > 100){
                    fail(rs , "You are more than 100 km from this city, so a live trip cannot start here");
                    return ;
                }
                places[0].name = "My_Location" ;
                places[0].lat = lat ;
                places[0].lon = lon ;
            }
            TripRequest req ;
            req.hours = number(rq.get_param_value("hours") , live ? 0.1 : 1 , 168 , -1);
            req.budget = number(rq.get_param_value("budget") , 0 , 100000 , -1);
            req.mode = (int)number(rq.get_param_value("mode") , 0 , 2 , -1);
            if(req.hours < 0){
                fail(rs , "Time must be between 1 and 168 hours");
                return ;
            }
            if(req.budget < 0){
                fail(rs , "Budget must be between 0 and 100000");
                return ;
            }
            if(req.mode < 0){
                fail(rs , "Choose Fastest, Cheapest or Balanced");
                return ;
            }
            for(string v : split(rq.get_param_value("vibes") , ',')){
                int k = (int)number(v , 0 , 4 , -1);
                if(k >= 0) req.vibe[k] = true ;
            }
            vector<bool> seen(places.size() , false);
            for(string v : split(rq.get_param_value("places") , ',')){
                int id = (int)number(v , 1 , places.size() - 1 , -1);
                if(id > 0 && !seen[id]){
                    seen[id] = true ;
                    req.chosen.push_back(id);
                }
            }
            if(req.chosen.empty()){
                fail(rs , "Choose at least one place");
                return ;
            }
            if((int)req.chosen.size() > HK_LIMIT - 1){
                fail(rs , "Choose at most " + to_string(HK_LIMIT - 1) + " places");
                return ;
            }

            Graph city ;
            buildGraph(city , places , vehicles);
            Weights modes[3] = {FASTEST , CHEAPEST , BALANCED} ;
            vector<int> stops = {0} ;
            for(int p : req.chosen) stops.push_back(p);
            CostTable t = buildTable(city , stops , modes[req.mode]);
            Plan plan = choosePlan(req , places , stops , t);

            if(plan.order.size() <= 1){
                rs.set_content("{\"ok\":true,\"empty\":true,\"message\":\"No plan fits your limits. Try more time or more money.\"}" , "application/json");
                return ;
            }

            string algoUsed = plan.order.size() <= 2 ? "Direct" :
                              (int)plan.order.size() <= BNB_LIMIT ? "Branch & Bound + 2-opt" :
                              (int)plan.order.size() <= HK_LIMIT ? "Held-Karp DP" : "2-opt Heuristic" ;

            string out = "{\"ok\":true,\"empty\":false,\"algo\":" + q(algoUsed) + ",\"totals\":{\"time\":" + d(plan.time) + ",\"cost\":" + d(plan.cost)
                       + ",\"limitTime\":" + d(req.hours * 60 , 0) + ",\"limitCost\":" + d(req.budget , 0)
                       + ",\"visited\":" + to_string(plan.order.size() - 1) + ",\"asked\":" + to_string(req.chosen.size()) + "},\"rows\":[" ;

            double clock = number(rq.get_param_value("start") , 0 , 1439 , START_MIN) ;
            bool firstRow = true ;
            auto addRow = [&](double at , const string& title , const string& detail , bool travel ,
                              double la1 = 0 , double lo1 = 0 , double la2 = 0 , double lo2 = 0 ,
                              const string& mode = "" , const string& placeName = "" , double ticket = 0 , bool night = false){
                int day = (int)(at / 1440) + 1 ;      // day 1 starts at 00:00 of the first day
                string tm = day > 1 ? "Day " + to_string(day) + " \xC2\xB7 " + clockText(at) : clockText(at) ;
                out += string(firstRow ? "" : ",") + "{\"time\":" + q(tm) + ",\"day\":" + to_string(day) + ",\"title\":" + q(title)
                     + ",\"detail\":" + q(detail) + ",\"travel\":" + (travel ? "true" : "false")
                     + ",\"fromLat\":" + d(la1 , 6) + ",\"fromLon\":" + d(lo1 , 6)
                     + ",\"toLat\":" + d(la2 , 6) + ",\"toLon\":" + d(lo2 , 6)
                     + ",\"mode\":" + q(mode) + ",\"place\":" + q(placeName) + ",\"ticket\":" + d(ticket , 0) + ",\"night\":" + (night ? "true" : "false") + "}" ;
                firstRow = false ;
            };

            // each day is active from 09:00 to 19:00; after 19:00 the plan rests and goes on at 09:00 of the next day
            const double DAY_START = 9 * 60 , DAY_END = 19 * 60 ;
            auto nightIfLate = [&](){
                if(!live && fmod(clock , 1440) >= DAY_END){
                    clock = (floor(clock / 1440) + 1) * 1440 + DAY_START ;
                    addRow(clock , "Overnight rest" , "Lodging is not included in your budget" , false , 0 , 0 , 0 , 0 , "" , "" , 0 , true);
                }
            };

            const Place& st = places[stops[0]] ;
            addRow(clock , "Start at " + prettyName(st.name) , "" , false , st.lat , st.lon , st.lat , st.lon , "" , prettyName(st.name) , 0);

            for(int i = 0 ; i + 1 < plan.order.size() ; i++){
                int a = stops[plan.order[i]] , b = stops[plan.order[i + 1]] ;
                PathResult r = dijkstra(city , a , b);
                vector<int> path = getPath(r , b);
                for(int k = 0 ; k + 1 < path.size() ; k++){
                    nightIfLate();
                    Edge e = bestEdge(city , path[k] , path[k + 1]);
                    string mode = e.mode >= 0 ? vehicles[e.mode].name : "Travel" ;
                    const Place& p1 = places[path[k]] ;
                    const Place& p2 = places[path[k + 1]] ;
                    addRow(clock , prettyName(mode) + " to " + prettyName(p2.name) ,
                           roundText(e.time) + " min, Rs " + roundText(e.cost) , true ,
                           p1.lat , p1.lon , p2.lat , p2.lon , mode , prettyName(p2.name) , 0);
                    clock += e.time ;
                }
                nightIfLate();
                const Place& pl = places[b] ;
                addRow(clock , "Visit " + prettyName(pl.name) ,
                       roundText(pl.visitMin) + " min, ticket Rs " + roundText(pl.ticket) , false ,
                       pl.lat , pl.lon , pl.lat , pl.lon , "" , prettyName(pl.name) , pl.ticket);
                clock += pl.visitMin ;
            }
            addRow(clock , "Plan finished" , "" , false);

            out += "],\"route\":[" ;
            for(int i = 0 ; i < plan.order.size() ; i++){
                Place& p = places[stops[plan.order[i]]] ;
                out += string(i ? "," : "") + "{\"name\":" + q(prettyName(p.name)) + ",\"lat\":" + d(p.lat , 6)
                     + ",\"lon\":" + d(p.lon , 6) + ",\"ticket\":" + d(p.ticket , 0) + "}" ;
            }
            out += "],\"skipped\":[" ;
            bool firstSkip = true ;
            for(int c : req.chosen){
                bool used = false ;
                for(int pos : plan.order){
                    if(pos != 0 && stops[pos] == c) used = true ;
                }
                if(!used){
                    out += string(firstSkip ? "" : ",") + q(prettyName(places[c].name));
                    firstSkip = false ;
                }
            }
            rs.set_content(out + "]}" , "application/json");
        }catch(const exception&){
            fail(rs , "Something went wrong while making the plan");
        }
    });

    if(!svr.set_mount_point("/" , "./web")){
        cout << "Cannot find the web folder. Run this program from the project folder.\n";
        return 1 ;
    }

    int port = 8080 ;
    if(const char* env_p = getenv("PORT")){
        int p = atoi(env_p);
        if(p > 0 && p < 65536) port = p ;
    }
    string host = "127.0.0.1" ;                       // only this computer, safe for a lab demo
    if(const char* h = getenv("HOST")) host = h ;
    else if(getenv("PORT")) host = "0.0.0.0" ;        // a hosting service sets PORT, so listen for everyone
    cout << "YatraMitra is running on http://" << host << ":" << port
         << (host == "127.0.0.1" ? " (only this computer can open it)" : "") << "\n";
    if(!svr.listen(host.c_str() , port)){
        cout << "Could not start the server. Is port " << port << " already in use?\n";
        return 1 ;
    }
    return 0 ;
}