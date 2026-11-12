#pragma once
#include "score.h"
#include <cstdlib>
using namespace std ;

const string VIBES[5] = {"History","Photo spots","Spiritual","Food","Chill"} ;
const string MODES[3] = {"Fastest","Cheapest","Balanced"} ;

struct TripRequest {
    string country , city ;
    vector<int> chosen ;     // place numbers the user picked (1 to n-1)
    double hours = 0 ;
    double budget = 0 ;
    int mode = 2 ;           // 0 fastest, 1 cheapest, 2 balanced
    bool vibe[5] = {false,false,false,false,false} ;
};

int readInt(const string& prompt , int lo , int hi){
    int x ;
    while(true){
        cout << prompt ;
        if(cin >> x && x >= lo && x <= hi) return x ;
        if(cin.eof()){
            cout << "\nInput ended\n";
            exit(0);
        }
        cin.clear();
        cin.ignore(10000 , '\n');
        cout << "Please enter a number from " << lo << " to " << hi << "\n";
    }
}

double readDouble(const string& prompt , double lo , double hi){
    double x ;
    while(true){
        cout << prompt ;
        if(cin >> x && x >= lo && x <= hi) return x ;
        if(cin.eof()){
            cout << "\nInput ended\n";
            exit(0);
        }
        cin.clear();
        cin.ignore(10000 , '\n');
        cout << "Please enter a number from " << lo << " to " << hi << "\n";
    }
}

bool loadIndex(const string& path , vector<string>& country , vector<string>& city){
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
    country.assign(n , "");
    city.assign(n , "");
    for(int i = 0 ; i < n ; i++){
        in >> country[i] >> city[i];
    }
    if(!in){
        cout << "Bad data in " << path << "\n";
        return false ;
    }
    return true ;
}

bool askRequest(TripRequest& req , vector<Place>& places , vector<Vehicle>& vehicles){
    vector<string> country , city ;
    if(!loadIndex("data/index.txt" , country , city)) return false ;

    vector<string> countries ;
    for(string c : country){
        if(find(countries.begin() , countries.end() , c) == countries.end()){
            countries.push_back(c);
        }
    }
    cout << "\nChoose a country:\n";
    for(int i = 0 ; i < countries.size() ; i++){
        cout << " " << i + 1 << ". " << countries[i] << "\n";
    }
    req.country = countries[readInt("Country number: " , 1 , countries.size()) - 1] ;

    vector<string> cities ;
    for(int i = 0 ; i < country.size() ; i++){
        if(country[i] == req.country) cities.push_back(city[i]);
    }
    cout << "\nChoose a city:\n";
    for(int i = 0 ; i < cities.size() ; i++){
        cout << " " << i + 1 << ". " << cities[i] << "\n";
    }
    req.city = cities[readInt("City number: " , 1 , cities.size()) - 1] ;

    string folder = "data/" + req.country + "/" + req.city + "/" ;
    if(!loadPlaces(folder + "places.txt" , places)) return false ;
    if(!loadVehicles(folder + "vehicles.txt" , vehicles)) return false ;

    cout << "\nPlaces in " << req.city << " (you start at " << places[0].name << "):\n";
    for(int i = 1 ; i < places.size() ; i++){
        cout << " " << i << ". " << places[i].name << " (visit " << places[i].visitMin << " min)\n";
    }
    cout << "Enter place numbers one by one, 0 to finish\n";
    vector<bool> picked(places.size() , false);
    while(true){
        int x = readInt("Place number: " , 0 , places.size() - 1);
        if(x == 0) break ;
        if(picked[x]){
            cout << "Already chosen\n";
            continue ;
        }
        picked[x] = true ;
        req.chosen.push_back(x);
    }
    if(req.chosen.empty()){
        cout << "No places chosen\n";
        return false ;
    }

    req.hours = readDouble("\nTime available in hours (1 to 24): " , 1 , 24);
    req.budget = readDouble("Budget in rupees (0 to 100000): " , 0 , 100000);
    cout << "\nWhat matters most?\n";
    for(int i = 0 ; i < 3 ; i++){
        cout << " " << i + 1 << ". " << MODES[i] << "\n";
    }
    req.mode = readInt("Priority: " , 1 , 3) - 1 ;

    cout << "\nPick your vibes, 0 to finish:\n";
    for(int i = 0 ; i < 5 ; i++){
        cout << " " << i + 1 << ". " << VIBES[i] << "\n";
    }
    while(true){
        int k = readInt("Vibe number: " , 0 , 5);
        if(k == 0) break ;
        req.vibe[k - 1] = true ;
    }
    return true ;
}

void printRequest(const TripRequest& req , const vector<Place>& places){
    cout << "\nYour trip request\n";
    cout << "City: " << req.city << ", " << req.country << "\n";
    cout << "Start: " << places[0].name << "\n";
    cout << "Places:";
    for(int p : req.chosen){
        cout << " " << places[p].name ;
    }
    cout << "\nTime: " << req.hours << " hours, budget: Rs " << req.budget << "\n";
    cout << "Priority: " << MODES[req.mode] << "\n";
    cout << "Vibes:";
    for(int k = 0 ; k < 5 ; k++){
        if(req.vibe[k]) cout << " " << VIBES[k] ;
    }
    cout << "\n";
}