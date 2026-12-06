// Differential tests + benchmark: Dijkstra vs CSA vs Pareto on random queries.
// Usage: ./bench_run [data_dir] [queries]
// Example: ./bench_run data/synthetic 1000
#include "../src/pareto.h"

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

    // 1b) Pareto checks: fastest option == CSA answer, and options really are a trade-off
    Pareto par; par.build(tt);
    int pBad = 0, multi = 0;
    for (auto& q : qs) {
        auto opts = par.query(q[0], q[1], q[2], 10);
        int best = arrivalOf(csa.earliestArrival(q[0], q[1], q[2]));
        bool ok = opts.empty() ? best == INT_MAX : opts[0].arrival == best;
        for (int i = 0; i + 1 < (int)opts.size(); i++)   // later options: slower but fewer changes
            ok &= opts[i].arrival < opts[i + 1].arrival && opts[i].changes > opts[i + 1].changes;
        for (auto& o : opts)                              // legs must chain in time and place
            for (int i = 0; i + 1 < (int)o.legs.size(); i++)
                ok &= o.legs[i].to == o.legs[i + 1].from && o.legs[i].arr <= o.legs[i + 1].dep;
        if (opts.size() > 1) multi++;
        if (!ok) pBad++;
    }
    cout << "Pareto test:       " << Q - pBad << "/" << Q << " queries consistent"
         << (pBad ? "  <-- BUG!" : "  (OK)") << "   [" << multi << " had a real time-vs-changes trade-off]\n\n";

    // 1c) With a 2-minute change time: CSA vs Pareto-fastest must agree, every change
    //     must leave >= 120 s, and arrivals can never be EARLIER than with no change time.
    const int CH = 120;
    CSA csa2; csa2.build(tt, CH);
    Pareto par2; par2.build(tt, CH);
    int cBad = 0, slower = 0;
    for (auto& q : qs) {
        auto legs = csa2.earliestArrival(q[0], q[1], q[2]);
        auto opts = par2.query(q[0], q[1], q[2], 10);
        int a = arrivalOf(legs), base = arrivalOf(csa.earliestArrival(q[0], q[1], q[2]));
        bool ok = opts.empty() ? a == INT_MAX : opts[0].arrival == a;
        ok &= a >= base;
        if (a > base) slower++;
        auto chk = [&](const vector<Leg>& L) {
            for (int i = 0; i + 1 < (int)L.size(); i++)
                if (L[i].trip != L[i + 1].trip)
                    ok &= L[i].to == L[i + 1].from && L[i].arr + CH <= L[i + 1].dep;
        };
        chk(legs);
        for (auto& o : opts) chk(o.legs);
        if (!ok) cBad++;
    }
    cout << "Change-time test:  " << Q - cBad << "/" << Q << " queries consistent"
         << (cBad ? "  <-- BUG!" : "  (OK)") << "   [" << slower << " got later because of the 2-min rule]\n\n";

    // 2) Speed
    auto timeIt = [&](auto&& run) {
        long long work = 0;
        auto t0 = chrono::high_resolution_clock::now();
        for (auto& q : qs) { long long w = 0; run(q, &w); work += w; }
        auto t1 = chrono::high_resolution_clock::now();
        double ms = chrono::duration<double, milli>(t1 - t0).count();
        return make_pair(ms / Q, (double)work / Q);
    };
    auto [dMs, dWork] = timeIt([&](auto& q, long long* w) { dij.earliestArrival(q[0], q[1], q[2], w); });
    auto [cMs, cWork] = timeIt([&](auto& q, long long* w) { csa.earliestArrival(q[0], q[1], q[2], w); });
    auto [pMs, pWork] = timeIt([&](auto& q, long long* w) { *w = par.query(q[0], q[1], q[2]).size(); });

    printf("| Algorithm | Avg query time | Avg work per query      |\n");
    printf("|-----------|----------------|-------------------------|\n");
    printf("| Dijkstra  | %10.4f ms  | %8.0f stations popped |\n", dMs, dWork);
    printf("| CSA       | %10.4f ms  | %8.0f connections     |\n", cMs, cWork);
    printf("| Pareto    | %10.4f ms  | %8.2f options (avg)   |\n", pMs, pWork);
    printf("\nSpeedup (Dijkstra / CSA): %.2fx\n", dMs / cMs);
}
