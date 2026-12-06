#pragma once
#include <bits/stdc++.h>
using namespace std;

// One hop of one train: station -> next station
struct Connection {
    int from, to;   // station indices
    int dep, arr;   // time in seconds after midnight
    int trip;       // trip index
};

struct Timetable {
    vector<string> stopId, stopName;      // index -> id / name
    unordered_map<string,int> stopIdx;    // id -> index
    vector<string> tripId;
    unordered_map<string,int> tripIdx;
    vector<Connection> conns;

    // "08:10:00" -> 29400   (hours can be > 24 in GTFS, that's fine)
    static int toSec(const string& s) {
        int h = 0, m = 0, sec = 0;
        sscanf(s.c_str(), "%d:%d:%d", &h, &m, &sec);
        return h * 3600 + m * 60 + sec;
    }

    // 29400 -> "08:10"
    static string fmt(int t) {
        char buf[16];
        sprintf(buf, "%02d:%02d", t / 3600, (t / 60) % 60);
        return buf;
    }

    // Split one CSV line; handles "quoted, names" and Windows \r
    static vector<string> split(const string& line) {
        vector<string> out; string cur; bool inQ = false;
        for (char c : line) {
            if (c == '"') inQ = !inQ;
            else if (c == ',' && !inQ) { out.push_back(cur); cur.clear(); }
            else if (c != '\r') cur += c;
        }
        out.push_back(cur);
        return out;
    }

    // Find which column has a given name in the header row
    static int col(const vector<string>& header, const string& name) {
        for (int i = 0; i < (int)header.size(); i++) {
            string h = header[i];
            if (h.size() >= 3 && (unsigned char)h[0] == 0xEF) h = h.substr(3); // strip BOM
            if (h == name) return i;
        }
        throw runtime_error("Column not found: " + name);
    }

    int getStop(const string& id) {
        auto it = stopIdx.find(id);
        if (it != stopIdx.end()) return it->second;
        int k = stopId.size();
        stopIdx[id] = k; stopId.push_back(id); stopName.push_back(id);
        return k;
    }

    int getTrip(const string& id) {
        auto it = tripIdx.find(id);
        if (it != tripIdx.end()) return it->second;
        int k = tripId.size();
        tripIdx[id] = k; tripId.push_back(id);
        return k;
    }

    void loadStops(const string& path) {
        ifstream in(path);
        if (!in) throw runtime_error("Cannot open " + path);
        string line; getline(in, line);
        auto header = split(line);
        int cId = col(header, "stop_id"), cName = col(header, "stop_name");
        while (getline(in, line)) {
            if (line.empty() || line == "\r") continue;
            auto f = split(line);
            int k = getStop(f[cId]);
            stopName[k] = f[cName];
        }
    }

    void loadStopTimes(const string& path) {
        ifstream in(path);
        if (!in) throw runtime_error("Cannot open " + path);
        string line; getline(in, line);
        auto header = split(line);
        int cTrip = col(header, "trip_id"), cArr = col(header, "arrival_time");
        int cDep = col(header, "departure_time"), cStop = col(header, "stop_id");
        int cSeq = col(header, "stop_sequence");

        // trip -> list of (sequence, stop, arrival, departure)
        unordered_map<int, vector<array<int,4>>> rows;
        while (getline(in, line)) {
            if (line.empty() || line == "\r") continue;
            auto f = split(line);
            int t = getTrip(f[cTrip]);
            rows[t].push_back({stoi(f[cSeq]), getStop(f[cStop]),
                               toSec(f[cArr]), toSec(f[cDep])});
        }

        // Each consecutive pair of stops in a trip = one connection
        for (auto& [t, r] : rows) {
            sort(r.begin(), r.end());   // by stop_sequence
            for (int i = 0; i + 1 < (int)r.size(); i++)
                conns.push_back({r[i][1], r[i+1][1], r[i][3], r[i+1][2], t});
        }

        // Sort by departure time (CSA on Day 3 needs this)
        sort(conns.begin(), conns.end(),
             [](const Connection& a, const Connection& b) { return a.dep < b.dep; });
    }

    void load(const string& dir) {
        loadStops(dir + "/stops.txt");
        loadStopTimes(dir + "/stop_times.txt");
    }
};