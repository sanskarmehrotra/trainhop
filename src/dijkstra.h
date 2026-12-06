#pragma once
#include "timetable.h"

// One ride segment: from -> to on a trip
struct Leg { int from, to, dep, arr, trip; };

struct TDGraph {
    struct Dep  { int dep, arr, trip; };
    struct Edge { int to; vector<Dep> times; };   // all departures u->to, sorted
    vector<vector<Edge>> adj;

    // Build the time-dependent graph from the connections
    void build(const Timetable& tt) {
        int n = tt.stopId.size();
        adj.assign(n, {});
        vector<unordered_map<int,int>> where(n);  // where[u][v] = index of edge u->v in adj[u]
        for (auto& c : tt.conns) {
            auto it = where[c.from].find(c.to);
            int k;
            if (it == where[c.from].end()) {
                k = adj[c.from].size();
                where[c.from][c.to] = k;
                adj[c.from].push_back({c.to, {}});
            } else k = it->second;
            adj[c.from][k].times.push_back({c.dep, c.arr, c.trip});
        }
        for (auto& row : adj)
            for (auto& e : row)
                sort(e.times.begin(), e.times.end(),
                     [](const Dep& a, const Dep& b) { return a.dep < b.dep; });
    }

    // Earliest arrival from src (at time T) to dst. Empty = no route.
    vector<Leg> earliestArrival(int src, int dst, int T, long long* explored = nullptr) {
        const int INF = INT_MAX;
        int n = adj.size();
        vector<int> best(n, INF);
        vector<Leg> via(n, {-1, -1, 0, 0, -1});
        priority_queue<pair<int,int>, vector<pair<int,int>>, greater<>> pq;  // (time, station)

        best[src] = T;
        pq.push({T, src});
        long long cnt = 0;

        while (!pq.empty()) {
            auto [t, u] = pq.top(); pq.pop();
            if (t > best[u]) continue;     // outdated entry
            cnt++;
            if (u == dst) break;           // earliest arrival found

            for (auto& e : adj[u]) {
                // Binary search: first train leaving at or after time t
                auto it = lower_bound(e.times.begin(), e.times.end(), t,
                          [](const Dep& d, int x) { return d.dep < x; });
                if (it == e.times.end()) continue;   // no more trains today

                if (it->arr < best[e.to]) {
                    best[e.to] = it->arr;
                    via[e.to]  = {u, e.to, it->dep, it->arr, it->trip};
                    pq.push({it->arr, e.to});
                }
            }
        }
        if (explored) *explored = cnt;

        vector<Leg> path;
        if (best[dst] == INF) return path;
        for (int v = dst; v != src; v = via[v].from) path.push_back(via[v]);
        reverse(path.begin(), path.end());
        return path;
    }
};
