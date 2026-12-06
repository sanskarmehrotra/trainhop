#include "pareto.h"
#include "trie.h"

// Find a station: exact id/name first, then autocomplete by prefix with a trie.
// Returns -1 if not found, -2 if the prefix matches several stations (suggestions printed).
int findStop(const Timetable& tt, const Trie& trie, const string& q, const string& role) {
    string lq = Trie::low(q);
    for (int i = 0; i < (int)tt.stopId.size(); i++)
        if (Trie::low(tt.stopId[i]) == lq || Trie::low(tt.stopName[i]) == lq) return i;

    auto ids = trie.query(q);
    if (ids.size() == 1) {
        cout << "(" << role << " \"" << q << "\" -> " << tt.stopName[ids[0]] << ")\n";
        return ids[0];
    }
    if (ids.empty()) { cout << "No station starts with \"" << q << "\".\n"; return -1; }
    cout << "\"" << q << "\" matches " << ids.size() << " stations. Did you mean:\n";
    for (int i = 0; i < (int)ids.size() && i < 10; i++) cout << "  " << tt.stopName[ids[i]] << "\n";
    if (ids.size() > 10) cout << "  ...\n";
    return -2;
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
    int change = 120;   // seconds needed to change trains
    for (int i = 1; i + 1 < argc; i += 2) {
        string k = argv[i], v = argv[i + 1];
        if (k == "--from") from = v;
        else if (k == "--to") to = v;
        else if (k == "--at") at = v;
        else if (k == "--data") dir = v;
        else if (k == "--algo") algo = v;
        else if (k == "--change") change = stoi(v);
    }
    if (from.empty() || to.empty()) {
        cout << "Usage: ./trainhop --from A --to D --at 08:00 [--data data/mock] [--algo csa|dijkstra|pareto] [--change 120]\n";
        return 0;
    }

    Timetable tt;
    try { tt.load(dir); }
    catch (exception& e) { cerr << "Error: " << e.what() << "\n"; return 1; }

    Trie trie;
    for (int i = 0; i < (int)tt.stopName.size(); i++) trie.insert(tt.stopName[i], i);

    int s = findStop(tt, trie, from, "from"), d = findStop(tt, trie, to, "to");
    if (s < 0 || d < 0) return 1;
    if (s == d) { cout << "You are already there!\n"; return 0; }

    int T = Timetable::toSec(at);

    if (algo == "pareto") {
        Pareto p; p.build(tt, change);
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
    if (algo == "dijkstra") {
        if (change) cout << "(note: dijkstra ignores change time; use --algo csa for realistic routes)\n";
        TDGraph g; g.build(tt); legs = g.earliestArrival(s, d, T);
    } else {
        CSA c; c.build(tt, change); legs = c.earliestArrival(s, d, T);
    }

    if (legs.empty()) cout << "No route found after " << at << ".\n";
    else printJourney(tt, legs, T);
}
