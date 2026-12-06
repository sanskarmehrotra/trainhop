#pragma once
#include "dijkstra.h"   // for Leg

// Connection Scan Algorithm (CSA)
// Connections are already sorted by departure time (see Timetable::loadStopTimes).
// One left-to-right scan over that array answers an earliest-arrival query.
struct CSA {
    const Timetable* tt = nullptr;
    int change = 0;   // minimum seconds needed to change trains at a station
    void build(const Timetable& t, int changeSec = 0) { tt = &t; change = changeSec; }

    vector<Leg> earliestArrival(int src, int dst, int T, long long* scanned = nullptr) {
        const int INF = INT_MAX;
        const auto& C = tt->conns;
        int n = tt->stopId.size(), m = tt->tripId.size();

        vector<int> earliest(n, INF);     // earliest known arrival at each station
        vector<int> enter(m, -1);         // connection where we boarded each trip (-1 = not on it)
        vector<pair<int,int>> inLeg(n, {-1, -1});   // (boarding conn, alighting conn) that reaches station
        earliest[src] = T;

        // Binary search: skip every train that left before T
        int i = lower_bound(C.begin(), C.end(), T,
                [](const Connection& c, int x) { return c.dep < x; }) - C.begin();

        long long cnt = 0;
        for (; i < (int)C.size(); i++) {
            const Connection& c = C[i];
            if (c.dep >= earliest[dst]) break;      // nothing later can arrive earlier
            cnt++;

            // Can we be on this train? Either already riding it, or standing at c.from in time.
            // Changing trains needs `change` seconds, except at the start (you're already on the platform).
            if (enter[c.trip] == -1 && earliest[c.from] != INF &&
                earliest[c.from] + (c.from == src ? 0 : change) <= c.dep) enter[c.trip] = i;
            if (enter[c.trip] == -1) continue;

            if (c.arr < earliest[c.to]) {
                earliest[c.to] = c.arr;
                inLeg[c.to] = {enter[c.trip], i};
            }
        }
        if (scanned) *scanned = cnt;

        // Rebuild the journey: one Leg per train ride
        vector<Leg> path;
        if (earliest[dst] == INF) return path;
        for (int v = dst; v != src; ) {
            auto [b, a] = inLeg[v];
            path.push_back({C[b].from, C[a].to, C[b].dep, C[a].arr, C[b].trip});
            v = C[b].from;
        }
        reverse(path.begin(), path.end());
        return path;
    }
};
