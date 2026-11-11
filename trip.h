#pragma once
#include "graph.h"
using namespace std ;

struct Place {
    string name ;
    double lat , lon ;
    double visitMin ;   // minutes spent at the place
    double ticket ;     // rupees
    double vibe[5] ;    // history, photo, spiritual, food, chill (0 to 10)
};

struct Vehicle {
    string name ;
    double speed ;      // km per hour
    double base ;       // base fare in rupees
    double perKm ;      // rupees for each km
    double factor ;     // road factor (road km / straight km)
    double wait ;       // waiting minutes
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
    int n ;
    in >> n ;
    if(!in || n <= 0){
        cout << "Bad data in " << path << "\n";
        return false ;
    }
    vehicles.assign(n , Vehicle());
    for(int i = 0 ; i < n ; i++){
        Vehicle& v = vehicles[i] ;
        in >> v.name >> v.speed >> v.base >> v.perKm >> v.factor >> v.wait ;
    }
    if(!in){
        cout << "Bad data in " << path << "\n";
        return false ;
    }
    return true ;
}