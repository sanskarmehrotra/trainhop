#pragma once
#include "csa.h"

// Pareto-optimal journeys: "fastest" vs "fewest train changes".
// Round-based CSA: round k = earliest arrival using AT MOST k trains.
// An option is kept only if it arrives strictly earlier than every option
// with fewer trains, so no option is beaten on both time AND changes.
struct ParetoOption {
    int arrival;          // seconds after midnight
    int changes;          // number of train changes = trains used - 1
    vector<Leg> legs;     // one Leg per train ride
};

struct Pareto {
    const Timetable* tt = nullptr;
    int change = 0;   // minimum seconds needed to change trains
    void build(const Timetable& t, int changeSec = 0) { tt = &t; change = changeSec; }

    vector<ParetoOption> query(int src, int dst, int T, int maxTrains = 6) {
        const int INF = INT_MAX;
        const auto& C = tt->conns;
        int n = tt->stopId.size(), m = tt->tripId.size();

        vector<int> prev(n, INF);   // best arrival using <= k-1 trains
        prev[src] = T;
        // inLeg[k][s] = (boarding conn, alighting conn) of the last ride that reaches s using <= k trains
        vector<vector<pair<int,int>>> inLeg(1, vector<pair<int,int>>(n, {-1, -1}));
        vector<ParetoOption> options;

        int start = lower_bound(C.begin(), C.end(), T,
                    [](const Connection& c, int x) { return c.dep < x; }) - C.begin();

        for (int k = 1; k <= maxTrains; k++) {
            vector<int> cur = prev;                 // using <= k trains is never worse than <= k-1
            inLeg.push_back(inLeg.back());
            auto& in = inLeg[k];
            vector<int> enter(m, -1);
            bool improved = false;

            for (int i = start; i < (int)C.size(); i++) {
                const Connection& c = C[i];
                if (c.dep >= cur[dst]) break;
                // KEY LINE: you may only BOARD a new train at a station reached with <= k-1 trains (prev).
                if (enter[c.trip] == -1 && prev[c.from] != INF &&
                    prev[c.from] + (c.from == src ? 0 : change) <= c.dep) enter[c.trip] = i;
                if (enter[c.trip] == -1) continue;
                if (c.arr < cur[c.to]) {
                    cur[c.to] = c.arr;
                    in[c.to] = {enter[c.trip], i};
                    improved = true;
                }
            }

            if (cur[dst] < prev[dst]) {             // strictly faster with one more train -> new option
                ParetoOption opt{cur[dst], k - 1, {}};
                int v = dst, r = k;
                while (v != src) {
                    auto [b, a] = inLeg[r][v];
                    opt.legs.push_back({C[b].from, C[a].to, C[b].dep, C[a].arr, C[b].trip});
                    v = C[b].from;
                    r--;
                }
                reverse(opt.legs.begin(), opt.legs.end());
                opt.changes = (int)opt.legs.size() - 1;
                options.push_back(opt);
            }
            prev = cur;
            if (!improved) break;                   // nothing changed anywhere: more trains won't help
        }
        // Show fastest first
        reverse(options.begin(), options.end());
        return options;
    }
};
