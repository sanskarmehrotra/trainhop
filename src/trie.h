#pragma once
#include <bits/stdc++.h>
using namespace std;

// Trie for station-name autocomplete.
// Every node stores the ids of all stations whose name passes through it,
// so a prefix query is just "walk down the prefix, read the list": O(prefix length).
struct Trie {
    struct Node {
        map<char,int> next;   // map (not array[26]) because names have spaces, digits, etc.
        vector<int> ids;
    };
    vector<Node> t{Node()};   // node 0 = root

    static string low(string s) { for (auto& c : s) c = tolower((unsigned char)c); return s; }

    void insert(const string& name, int id) {
        int cur = 0;
        t[cur].ids.push_back(id);
        for (char ch : low(name)) {
            auto it = t[cur].next.find(ch);
            if (it == t[cur].next.end()) {
                t.push_back(Node());
                it = t[cur].next.emplace(ch, (int)t.size() - 1).first;
            }
            cur = it->second;
            t[cur].ids.push_back(id);
        }
    }

    // All station ids whose name starts with prefix (case-insensitive)
    vector<int> query(const string& prefix) const {
        int cur = 0;
        for (char ch : low(prefix)) {
            auto it = t[cur].next.find(ch);
            if (it == t[cur].next.end()) return {};
            cur = it->second;
        }
        return t[cur].ids;
    }
};
