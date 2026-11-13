#pragma once
#include "plan.h"
#include <random>
using namespace std ;

// Random places around Delhi. Place 0 is the start.
vector<Place> randomPlaces(int n , unsigned seed){
    mt19937 rng(seed);
    uniform_real_distribution<double> la(28.50 , 28.70) , lo(77.10 , 77.30) ;
    uniform_int_distribution<int> vis(30 , 90) , tick(0 , 30) , vb(0 , 10) ;
    vector<Place> places(n);
    for(int i = 0 ; i < n ; i++){
        Place& p = places[i] ;
        p.name = "P" + to_string(i) ;
        p.lat = la(rng) ;
        p.lon = lo(rng) ;
        p.visitMin = i == 0 ? 0 : vis(rng) ;
        p.ticket = i == 0 ? 0 : tick(rng) * 10 ;
        for(int k = 0 ; k < 5 ; k++){
            p.vibe[k] = i == 0 ? 0 : vb(rng) ;
        }
    }
    return places ;
}

TripRequest randomRequest(unsigned seed){
    mt19937 rng(seed);
    TripRequest req ;
    double hours[4] = {2 , 3 , 4 , 6} ;
    double budget[3] = {200 , 500 , 1000} ;
    req.hours = hours[rng() % 4] ;
    req.budget = budget[rng() % 3] ;
    req.mode = rng() % 3 ;
    for(int k = 0 ; k < 5 ; k++){
        req.vibe[k] = rng() % 2 ;
    }
    return req ;
}
