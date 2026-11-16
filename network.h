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
            // a vehicle is used only if the trip length is inside its window (Walk is capped at 3 km)
            int added = 0 ;
            for(int pass = 0 ; pass < 2 && added == 0 ; pass++){
                for(int k = 0 ; k < vehicles.size() ; k++){
                    Vehicle v = vehicles[k] ;
                    double dist = straight * v.factor ;
                    if(pass == 0){
                        double maxKm = v.maxKm ;
                        if(v.name == "Walk" && maxKm > MAX_WALK_KM) maxKm = MAX_WALK_KM ;
                        if(dist < v.minKm || dist > maxKm) continue ;
                    }
                    double time = dist / v.speed * 60 + v.wait ;
                    double cost = v.base + v.perKm * dist ;
                    g.addEdge(i , j , dist , time , cost , k);
                    added++ ;
                }
            }   // if no vehicle fits, the second pass uses all of them, so every pair stays connected
        }
    }
}
