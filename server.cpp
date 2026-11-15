#include "httplib.h"
#include "plan.h"
#include <sstream>
using namespace std ;

string q(const string& s){
    string o = "\"" ;
    for(char c : s){
        if(c == '"' || c == '\\') o += '\\' ;
        if(c == '\n') o += "\\n" ;
        else o += c ;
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
            TripRequest req ;
            req.hours = number(rq.get_param_value("hours") , 1 , 24 , 6);
            req.budget = number(rq.get_param_value("budget") , 0 , 100000 , 1500);
            req.mode = (int)number(rq.get_param_value("mode") , 0 , 2 , 2);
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
            if(req.chosen.size() > 15){
                fail(rs , "Choose at most 15 places");
                return ;
            }

            Graph city ;
            buildGraph(city , places , vehicles);
            Weights modes[3] = {FASTEST , CHEAPEST , BALANCED} ;
            vector<int> stops ;
            stops.push_back(0);
            for(int p : req.chosen) stops.push_back(p);
            CostTable t = buildTable(city , stops , modes[req.mode]);
            Plan plan = choosePlan(req , places , stops , t);

            if(plan.order.size() <= 1){
                rs.set_content("{\"ok\":true,\"empty\":true,\"message\":\"No plan fits your limits. Try more time or more money.\"}" , "application/json");
                return ;
            }
            string out = "{\"ok\":true,\"empty\":false,\"totals\":{\"time\":" + d(plan.time) + ",\"cost\":" + d(plan.cost)
                       + ",\"limitTime\":" + d(req.hours * 60 , 0) + ",\"limitCost\":" + d(req.budget , 0)
                       + ",\"visited\":" + to_string(plan.order.size() - 1) + ",\"asked\":" + to_string(req.chosen.size()) + "},\"rows\":[" ;
            vector<Row> rows = buildRows(plan , places , stops , city , vehicles);
            for(int i = 0 ; i < rows.size() ; i++){
                out += string(i ? "," : "") + "{\"time\":" + q(rows[i].time) + ",\"title\":" + q(rows[i].title)
                     + ",\"detail\":" + q(rows[i].detail) + ",\"travel\":" + (rows[i].travel ? "true" : "false") + "}" ;
            }
            out += "],\"route\":[" ;
            for(int i = 0 ; i < plan.order.size() ; i++){
                Place& p = places[stops[plan.order[i]]] ;
                out += string(i ? "," : "") + "{\"name\":" + q(prettyName(p.name)) + ",\"lat\":" + d(p.lat , 6) + ",\"lon\":" + d(p.lon , 6) + "}" ;
            }
            out += "],\"skipped\":[" ;
            bool first = true ;
            for(int c : req.chosen){
                bool used = false ;
                for(int pos : plan.order){
                    if(pos != 0 && stops[pos] == c) used = true ;
                }
                if(!used){
                    out += string(first ? "" : ",") + q(prettyName(places[c].name));
                    first = false ;
                }
            }
            rs.set_content(out + "]}" , "application/json");
        }catch(const exception& e){
            fail(rs , "Something went wrong while making the plan");
        }
    });

    if(!svr.set_mount_point("/" , "./web")){
        cout << "Cannot find the web folder. Run this program from the project folder.\n";
        return 1 ;
    }
    cout << "YatraMitra is running. Open http://127.0.0.1:8080 in your browser. Press Ctrl+C to stop.\n";
    if(!svr.listen("127.0.0.1" , 8080)){
        cout << "Could not start the server. Is port 8080 already in use?\n";
        return 1 ;
    }
    return 0 ;
}
