#pragma once
#include "trip.h"
using namespace std ;

const double MAX_WALK_KM = 3.0 ;   // nobody walks further than this

void buildGraph(Graph& g , const vector<Place>& places , const vector<Vehicle>& vehicles){
    int n = places.size();
    g.init(n);
    for(int i = 0 ; i < n ; i++){
        g.name[i] = places[i].name ;
        g.lat[i] = places[i].lat ;
        g.lon[i] = places[i].lon ;
    }

    for(int i = 0 ; i < n ; i++){
        for(int j = i + 1 ; j < n ; j++){
            double straight = Graph::haversineKm(places[i].lat , places[i].lon ,
                                                 places[j].lat , places[j].lon);
            for(int k = 0 ; k < vehicles.size() ; k++){
                Vehicle v = vehicles[k] ;
                double dist = straight * v.factor ;
                if(v.name == "Walk" && dist > MAX_WALK_KM) continue ;
                double time = dist / v.speed * 60 + v.wait ;
                double cost = v.base + v.perKm * dist ;
                g.addEdge(i , j , dist , time , cost , k);
            }
        }
    }
}