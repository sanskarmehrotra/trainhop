// Generates a synthetic metro-style timetable in GTFS format for testing & benchmarking.
// Usage: ./gen [out_dir] [stations] [lines] [seed]
// Example: ./gen data/synthetic 400 25 42
#include <bits/stdc++.h>
using namespace std;

string hms(int t) {
    char b[16];
    sprintf(b, "%02d:%02d:%02d", t / 3600, (t / 60) % 60, t % 60);
    return b;
}

int main(int argc, char* argv[]) {
    string dir = argc > 1 ? argv[1] : "data/synthetic";
    int N    = argc > 2 ? atoi(argv[2]) : 400;   // stations
    int L    = argc > 3 ? atoi(argv[3]) : 25;    // lines
    int seed = argc > 4 ? atoi(argv[4]) : 42;
    mt19937 rng(seed);
    auto rnd = [&](int a, int b) { return uniform_int_distribution<int>(a, b)(rng); };

    ofstream st(dir + "/stops.txt"), tm(dir + "/stop_times.txt");
    if (!st || !tm) { cerr << "Create the folder first: mkdir -p " << dir << "\n"; return 1; }

    st << "stop_id,stop_name\n";
    for (int i = 0; i < N; i++) st << "S" << i << ",Station " << i << "\n";

    tm << "trip_id,arrival_time,departure_time,stop_id,stop_sequence\n";
    // Every station gets onto at least one line, and every new line shares
    // a few stations with earlier lines (interchanges), so the network is connected.
    vector<int> perm(N);
    iota(perm.begin(), perm.end(), 0);
    shuffle(perm.begin(), perm.end(), rng);
    vector<int> used;                  // stations already on some line
    int pos = 0;                       // next unused station in perm
    long long trips = 0, rows = 0;

    for (int l = 0; l < L; l++) {
        int len = rnd(15, 30);
        int fresh = (l == 0) ? len : min(N - pos, max((N - pos) / (L - l), len * 2 / 3));
        vector<int> line;
        for (int k = 0; k < fresh && pos < N; k++) line.push_back(perm[pos++]);
        set<int> inLine(line.begin(), line.end());
        while ((int)line.size() < max(len, fresh + 3) && !used.empty()) {   // interchanges
            int s = used[rnd(0, (int)used.size() - 1)];
            if (inLine.insert(s).second) line.push_back(s);
        }
        for (int s : line) if (find(used.begin(), used.end(), s) == used.end()) used.push_back(s);
        shuffle(line.begin(), line.end(), rng);
        len = line.size();
        vector<int> hop(len - 1);
        for (auto& h : hop) h = rnd(2, 5) * 60;        // minutes between stations
        int headway = rnd(5, 10) * 60;                  // a train every 5-10 min
        int offset = rnd(0, headway - 1);

        for (int dir2 = 0; dir2 < 2; dir2++) {          // both directions
            vector<int> stops = line, hops = hop;
            if (dir2) { reverse(stops.begin(), stops.end()); reverse(hops.begin(), hops.end()); }
            for (int start = 5 * 3600 + 30 * 60 + offset; start <= 23 * 3600; start += headway) {
                string trip = "L" + to_string(l) + (dir2 ? "R" : "F") + "_" + to_string(start);
                int t = start;
                for (int k = 0; k < len; k++) {
                    int arr = t, dep = (k == 0) ? t : t + 30;   // 30 s dwell
                    tm << trip << "," << hms(arr) << "," << hms(dep) << ",S" << stops[k] << "," << k + 1 << "\n";
                    rows++;
                    if (k + 1 < len) t = dep + hops[k];
                }
                trips++;
            }
        }
    }
    cout << "Wrote " << N << " stations, " << trips << " trips, " << rows << " stop_times rows to " << dir << "\n";
}
