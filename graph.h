#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cmath>
using namespace std ;

struct Edge {
    int to ;
    double w ;       // weight the algorithms use (the score)
    double dist ;    // km
    double time ;    // minutes
    double cost ;    // rupees
    int mode = -1 ;  // which vehicle (position in the vehicles list), -1 if unknown
};

struct Graph {
    int n = 0;
    vector<string>name ;
    vector<double> lat , lon ;
    vector<vector<Edge>> adj ;

    void init(int nodes){
        n = nodes ;
        name.assign(n,"");
        lat.assign(n,0.0);
        lon.assign(n,0.0);
        adj.assign(n,{});

    }

    void addEdge(int u , int v , double w){
        adj[u].push_back({v,w});
        adj[v].push_back({u,w});


    }

    void addEdge(int u , int v , double dist , double time , double cost){
        adj[u].push_back({v,dist,dist,time,cost});
        adj[v].push_back({u,dist,dist,time,cost});
    }

    void addEdge(int u , int v , double dist , double time , double cost , int mode){
        adj[u].push_back({v,dist,dist,time,cost,mode});
        adj[v].push_back({u,dist,dist,time,cost,mode});
    }

    void print() const {
        for(int u = 0 ; u < n ; u++){
            cout << name[u] << ":";
            for(Edge e : adj[u]){
                cout << " " << name[e.to] << "(" << e.w << ")";
            }
                cout << "\n";       
        }
    }

    void printDetails() const {
        for(int u = 0 ; u < n ; u++){
            cout << name[u] << ":";
            for(Edge e : adj[u]){
                cout << " " << name[e.to] << "(" << e.dist << " km, "
                     << e.time << " min, Rs " << e.cost << ")";
            }
            cout << "\n";
        }
    }

    int roadCount() const {
        int total = 0 ;
        for(int u = 0 ; u < n; u++){
            total += adj[u].size();
        }
        return total/2 ;
    }

    static double haversineKm(double la1 , double lo1, double la2 , double lo2){
        const double PI = acos(-1.0) , R = 6371.0 , D = PI / 180.0 ;
        double dLa = (la2 - la1) * D , dLo = (lo2 - lo1) * D ;
        double a = sin(dLa / 2) * sin(dLa / 2)
                 + cos(la1 * D) * cos(la2 * D) * sin(dLo / 2) * sin(dLo / 2) ;
        return 2 * R * asin(sqrt(a)) ;
    }

    bool loadFile(const string& path){
        ifstream in(path);
        if(!in){
            cout << "Cannot open " << path << "\n";
            return false ;
        }
        int nodes , roads ;
        in >> nodes >> roads ;
        init(nodes);
        for(int i = 0 ; i < nodes ; i++){
            in >> name[i] >> lat[i] >> lon[i];
        }
        for(int i = 0 ; i < roads ; i++){
            int u , v ;
            in >> u >> v ;
            if(u < 0 || u >= n || v < 0 || v >= n){
                cout << "Bad road: " << u << " " << v << "\n";
                return false ;
            }
            addEdge(u , v , haversineKm(lat[u],lon[u],lat[v],lon[v]));
        }
        return true ;
    }

};