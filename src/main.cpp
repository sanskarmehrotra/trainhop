#include "timetable.h"

int main(int argc, char* argv[]) {
    string dir = (argc > 1) ? argv[1] : "data/mock";
    Timetable tt;
    try {
        tt.load(dir);
    } catch (exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    cout << "Stations:    " << tt.stopId.size() << "\n";
    cout << "Trips:       " << tt.tripId.size() << "\n";
    cout << "Connections: " << tt.conns.size() << "\n\n";

    for (auto& c : tt.conns) {
        cout << tt.tripId[c.trip] << ": "
             << tt.stopName[c.from] << " " << Timetable::fmt(c.dep) << "  ->  "
             << tt.stopName[c.to]   << " " << Timetable::fmt(c.arr) << "\n";
    }
}