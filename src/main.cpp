#include "pareto.h"

// Find a station by id or name (case-insensitive)
int findStop(const Timetable& tt, string q) {
    auto low = [](string s) { for (auto& c : s) c = tolower(c); return s; };
    q = low(q);
    for (int i = 0; i < (int)tt.stopId.size(); i++)
        if (low(tt.stopId[i]) == q || low(tt.stopName[i]) == q) return i;
    return -1;
}

void printJourney(const Timetable& tt, const vector<Leg>& legs, int T) {
    int i = 0;
    while (i < (int)legs.size()) {
        int j = i;   // merge consecutive legs on the same train
        while (j + 1 < (int)legs.size() && legs[j + 1].trip == legs[i].trip) j++;
        cout << Timetable::fmt(legs[i].dep) << "  Board " << tt.tripId[legs[i].trip]
             << " at " << tt.stopName[legs[i].from] << "\n";
        cout << Timetable::fmt(legs[j].arr) << "  Get off at "
             << tt.stopName[legs[j].to] << "\n";
        i = j + 1;
    }
    cout << "Total: " << (legs.back().arr - T) / 60 << " min\n";
}

int main(int argc, char* argv[]) {
    string dir = "data/mock", from, to, at = "08:00", algo = "csa";
    for (int i = 1; i + 1 < argc; i += 2) {
        string k = argv[i], v = argv[i + 1];
        if (k == "--from") from = v;
        else if (k == "--to") to = v;
        else if (k == "--at") at = v;
        else if (k == "--data") dir = v;
        else if (k == "--algo") algo = v;
    }
    if (from.empty() || to.empty()) {
        cout << "Usage: ./trainhop --from A --to D --at 08:00 [--data data/mock] [--algo csa|dijkstra|pareto]\n";
        return 0;
    }

    Timetable tt;
    try { tt.load(dir); }
    catch (exception& e) { cerr << "Error: " << e.what() << "\n"; return 1; }

    int s = findStop(tt, from), d = findStop(tt, to);
    if (s < 0 || d < 0) { cout << "Station not found.\n"; return 1; }
    if (s == d) { cout << "You are already there!\n"; return 0; }

    int T = Timetable::toSec(at);

    if (algo == "pareto") {
        Pareto p; p.build(tt);
        auto opts = p.query(s, d, T);
        if (opts.empty()) { cout << "No route found after " << at << ".\n"; return 0; }
        for (int i = 0; i < (int)opts.size(); i++) {
            cout << "Option " << i + 1 << ": arrive " << Timetable::fmt(opts[i].arrival) << ", "
                 << opts[i].changes << (opts[i].changes == 1 ? " change" : " changes")
                 << (i == 0 ? "  (fastest)" : "") << (i + 1 == (int)opts.size() && i ? "  (fewest changes)" : "") << "\n";
            printJourney(tt, opts[i].legs, T);
            cout << "\n";
        }
        return 0;
    }

    vector<Leg> legs;
    if (algo == "dijkstra") { TDGraph g; g.build(tt); legs = g.earliestArrival(s, d, T); }
    else                    { CSA c;     c.build(tt); legs = c.earliestArrival(s, d, T); }

    if (legs.empty()) cout << "No route found after " << at << ".\n";
    else printJourney(tt, legs, T);
}
