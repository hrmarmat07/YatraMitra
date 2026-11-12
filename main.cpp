#include "menu.h"

int main() {
    TripRequest req ;
    vector<Place> places ;
    vector<Vehicle> vehicles ;
    if (!askRequest(req , places , vehicles)) {
        return 1 ;
    }
    printRequest(req , places) ;
    return 0 ;
}