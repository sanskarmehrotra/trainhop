// Differential test + benchmark: Dijkstra vs CSA on random queries.
// Usage: ./bench [data_dir] [queries]
// Example: ./bench data/synthetic 1000
#include "../src/csa.h"

int arrivalOf(const vector<Leg>& p) { return p.empty() ? INT_MAX : p.back().arr; }

int main(int argc, char* argv[]) {
    string dir = argc > 1 ? argv[1] : "data/synthetic";
    int Q = argc > 2 ? atoi(argv[2]) : 1000;

    Timetable tt;
    try { tt.load(dir); }
    catch (exception& e) { cerr << "Error: " << e.what() << "\n"; return 1; }
    cout << "Loaded " << tt.stopId.size() << " stations, " << tt.tripId.size()
         << " trips, " << tt.conns.size() << " connections\n\n";

    TDGraph dij; dij.build(tt);
    CSA csa;     csa.build(tt);

    mt19937 rng(7);
    int n = tt.stopId.size();
    vector<array<int,3>> qs(Q);
    for (auto& q : qs) {
        q[0] = rng() % n;
        do q[1] = rng() % n; while (n > 1 && q[1] == q[0]);
        q[2] = 6 * 3600 + rng() % (14 * 3600);   // random time 06:00 - 20:00
    }

    // 1) Correctness: both algorithms must give the same arrival time
    int mismatches = 0, noRoute = 0;
    for (auto& q : qs) {
        int a = arrivalOf(dij.earliestArrival(q[0], q[1], q[2]));
        int b = arrivalOf(csa.earliestArrival(q[0], q[1], q[2]));
        if (a == INT_MAX) noRoute++;
        if (a != b) {
            if (++mismatches <= 5)
                cout << "MISMATCH " << tt.stopId[q[0]] << " -> " << tt.stopId[q[1]]
                     << " at " << Timetable::fmt(q[2]) << ": dijkstra=" << a << " csa=" << b << "\n";
        }
    }
    cout << "Differential test: " << Q - mismatches << "/" << Q << " queries agree"
         << (mismatches ? "  <-- BUG!" : "  (OK)") << "   [" << noRoute << " had no route]\n\n";

    // 2) Speed
    auto timeIt = [&](auto&& run) {
        long long work = 0;
        auto t0 = chrono::high_resolution_clock::now();
        for (auto& q : qs) { long long w = 0; run(q, &w); work += w; }
        auto t1 = chrono::high_resolution_clock::now();
        double ms = chrono::duration<double, milli>(t1 - t0).count();
        return make_pair(ms / Q, work / Q);
    };
    auto [dMs, dWork] = timeIt([&](auto& q, long long* w) { dij.earliestArrival(q[0], q[1], q[2], w); });
    auto [cMs, cWork] = timeIt([&](auto& q, long long* w) { csa.earliestArrival(q[0], q[1], q[2], w); });

    printf("| Algorithm | Avg query time | Avg work per query      |\n");
    printf("|-----------|----------------|-------------------------|\n");
    printf("| Dijkstra  | %10.4f ms  | %8lld stations popped |\n", dMs, dWork);
    printf("| CSA       | %10.4f ms  | %8lld connections     |\n", cMs, cWork);
    printf("\nSpeedup (Dijkstra / CSA): %.2fx\n", dMs / cMs);
}
