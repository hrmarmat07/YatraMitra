#pragma once
#include "graph.h"
#include <sstream>
using namespace std ;

struct Place {
    string name ;
    double lat , lon ;
    double visitMin ;   
    double ticket ;  
    double vibe[5] ; 
};

struct Vehicle {
    string name ;
    double speed ;     
    double base ;     
    double perKm ;     
    double factor ;    
    double wait ;       
    double minKm = 0 ;  
    double maxKm = 1e9 ;
};

bool loadPlaces(const string& path , vector<Place>& places){
    ifstream in(path);
    if(!in){
        cout << "Cannot open " << path << "\n";
        return false ;
    }
    int n ;
    in >> n ;
    if(!in || n <= 0){
        cout << "Bad data in " << path << "\n";
        return false ;
    }
    places.assign(n , Place());
    for(int i = 0 ; i < n ; i++){
        Place& p = places[i] ;
        in >> p.name >> p.lat >> p.lon >> p.visitMin >> p.ticket ;
        for(int k = 0 ; k < 5 ; k++){
            in >> p.vibe[k];
        }
    }
    if(!in){
        cout << "Bad data in " << path << "\n";
        return false ;
    }
    return true ;
}

bool loadVehicles(const string& path , vector<Vehicle>& vehicles){
    ifstream in(path);
    if(!in){
        cout << "Cannot open " << path << "\n";
        return false ;
    }
    string line ;
    int n = 0 ;
    if(!getline(in , line) || !(istringstream(line) >> n) || n <= 0){
        cout << "Bad data in " << path << "\n";
        return false ;
    }
    vehicles.clear();
    while((int)vehicles.size() < n && getline(in , line)){
        if(line.find_first_not_of(" \t\r") == string::npos) continue ;
        istringstream ls(line);
        Vehicle v ;
        if(!(ls >> v.name >> v.speed >> v.base >> v.perKm >> v.factor >> v.wait)){
            cout << "Bad data in " << path << "\n";
            return false ;
        }
        double lo , hi ;
        if(ls >> lo >> hi){
            v.minKm = lo ;
            v.maxKm = hi ;
        }
        vehicles.push_back(v);
    }
    if((int)vehicles.size() != n){
        cout << "Bad data in " << path << "\n";
        return false ;
    }
    return true ;
}
