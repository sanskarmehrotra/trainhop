// Unit tests on the tiny hand-checkable mock timetable (data/mock).
// Build & run from the repo root:
//   g++ -std=c++17 -O2 tests/test_mock.cpp -o test_run && ./test_run
#include "../src/pareto.h"
#include "../src/trie.h"

int passed = 0, failed = 0;
#define CHECK(cond, name) do { if (cond) passed++; else { failed++; cout << "FAIL: " << name << "\n"; } } while (0)

int arrivalOf(const vector<Leg>& p) { return p.empty() ? INT_MAX : p.back().arr; }
int sec(const string& s) { return Timetable::toSec(s); }

int main() {
    // ---------- parsing ----------
    CHECK(sec("08:10:00") == 29400, "toSec basic");
    CHECK(sec("25:10:00") == 90600, "toSec after midnight (GTFS allows hours > 24)");
    CHECK(sec("08:10") == 29400, "toSec without seconds");
    CHECK(Timetable::fmt(29400) == "08:10", "fmt");
    {
        auto f = Timetable::split("a,\"Rajiv Chowk, Delhi\",c\r");
        CHECK(f.size() == 3 && f[1] == "Rajiv Chowk, Delhi" && f[2] == "c", "split handles quotes and \\r");
    }

    Timetable tt;
    tt.load("data/mock");
    CHECK(tt.stopId.size() == 4, "4 stations");
    CHECK(tt.tripId.size() == 3, "3 trips");
    CHECK(tt.conns.size() == 4, "4 connections");
    bool sorted = is_sorted(tt.conns.begin(), tt.conns.end(),
                            [](const Connection& a, const Connection& b) { return a.dep < b.dep; });
    CHECK(sorted, "connections sorted by departure");

    int A = tt.stopIdx["A"], B = tt.stopIdx["B"], C = tt.stopIdx["C"], D = tt.stopIdx["D"];

    TDGraph dij; dij.build(tt);
    CSA csa;     csa.build(tt);          // no change time
    CSA csa6;    csa6.build(tt, 360);    // 6-minute change time
    Pareto par;  par.build(tt);
    Pareto par6; par6.build(tt, 360);

    // ---------- earliest arrival (Dijkstra and CSA must both get these) ----------
    struct Case { int s, d; string at; int expect; string name; };
    vector<Case> cases = {
        {A, D, "08:00", sec("08:30"), "A->D 08:00 = 08:30 via change at B"},
        {A, D, "08:01", sec("08:40"), "A->D 08:01 = 08:40 (missed T1, take T3)"},
        {A, D, "08:06", INT_MAX,      "A->D 08:06 = no route"},
        {A, C, "08:00", sec("08:20"), "A->C 08:00 = 08:20 (stay on T1)"},
        {B, D, "08:10", sec("08:30"), "B->D 08:10 = 08:30"},
        {D, A, "08:00", INT_MAX,      "D->A = no route (no trains that way)"},
    };
    for (auto& c : cases) {
        CHECK(arrivalOf(dij.earliestArrival(c.s, c.d, sec(c.at))) == c.expect, "dijkstra " + c.name);
        CHECK(arrivalOf(csa.earliestArrival(c.s, c.d, sec(c.at))) == c.expect, "csa " + c.name);
    }

    // ---------- path shape ----------
    {
        auto p = csa.earliestArrival(A, D, sec("08:00"));
        CHECK(p.size() == 2 && p[0].to == B && p[1].from == B, "csa path changes at B");
        auto q = csa.earliestArrival(A, C, sec("08:00"));
        CHECK(q.size() == 1, "staying on the same train is ONE leg (no fake change)");
    }

    // ---------- change time ----------
    // At B we arrive 08:10 and T2 leaves 08:15: OK with 2 min, impossible with 6 min.
    CHECK(arrivalOf(csa6.earliestArrival(A, D, sec("08:00"))) == sec("08:40"), "6-min change forces T3");
    CHECK(arrivalOf(csa6.earliestArrival(A, C, sec("08:00"))) == sec("08:20"), "change time doesn't apply when staying on train");
    CHECK(arrivalOf(csa6.earliestArrival(B, D, sec("08:15"))) == sec("08:30"), "no change time at the start station");

    // ---------- Pareto ----------
    {
        auto o = par.query(A, D, sec("08:00"));
        CHECK(o.size() == 2, "A->D has 2 Pareto options");
        CHECK(o.size() == 2 && o[0].arrival == sec("08:30") && o[0].changes == 1, "option 1: 08:30, 1 change");
        CHECK(o.size() == 2 && o[1].arrival == sec("08:40") && o[1].changes == 0, "option 2: 08:40, 0 changes");
        auto o6 = par6.query(A, D, sec("08:00"));
        CHECK(o6.size() == 1 && o6[0].changes == 0, "with 6-min change only the direct train remains");
        CHECK(par.query(A, D, sec("08:06")).empty(), "pareto no route");
    }

    // ---------- trie ----------
    {
        Trie t;
        for (int i = 0; i < (int)tt.stopName.size(); i++) t.insert(tt.stopName[i], i);
        CHECK(t.query("al").size() == 1 && t.query("al")[0] == A, "trie 'al' -> Alpha");
        CHECK(t.query("ALP").size() == 1, "trie is case-insensitive");
        CHECK(t.query("").size() == 4, "empty prefix matches all");
        CHECK(t.query("zz").empty(), "no match");
        Trie t2;
        t2.insert("Rajiv Chowk", 0); t2.insert("Rajouri Garden", 1); t2.insert("Hauz Khas", 2);
        CHECK(t2.query("raj").size() == 2, "trie prefix shared by two names");
        CHECK(t2.query("rajiv c").size() == 1, "trie handles spaces");
    }

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
