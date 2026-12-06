# TrainHop 🚆

**A time-dependent transit journey planner in C++17.** Give it a start station, a destination and a departure time; it finds the earliest arrival, and every sensible trade-off between *arriving sooner* and *changing trains less*.

```
$ ./trainhop --from al --to de --at 08:00 --algo pareto
(from "al" -> Alpha)
(to "de" -> Delta)
Option 1: arrive 08:30, 1 change  (fastest)
08:00  Board T1 at Alpha
08:10  Get off at Beta
08:15  Board T2 at Beta
08:30  Get off at Delta
Total: 30 min

Option 2: arrive 08:40, 0 changes  (fewest changes)
08:05  Board T3 at Alpha
08:40  Get off at Delta
Total: 40 min
```

---

## The problem: why plain Dijkstra isn't enough

On a road map, an edge always costs the same. On a timetable it doesn't: if the train leaves at **10:04** and you reach the platform at **10:05**, that "edge" now costs you a 9-minute wait for the next one. The cost of every edge depends on **when** you get there.

TrainHop reads standard **GTFS** timetable files (the format Google Maps uses) and answers three kinds of query:

| Query | Algorithm | File |
|---|---|---|
| Earliest arrival | Time-dependent Dijkstra | `src/dijkstra.h` |
| Earliest arrival (faster) | Connection Scan Algorithm | `src/csa.h` |
| Fastest vs fewest changes | Round-based CSA (Pareto) | `src/pareto.h` |

Plus realistic **minimum change times** and **trie-based station autocomplete**.

---

## Algorithms

### 1. Time-dependent Dijkstra
Each edge `u → v` stores *all* its departures, sorted by time. When Dijkstra is at `u` at time `t`, **binary search** (`lower_bound`) finds the next train in `O(log k)`. The priority queue is keyed on arrival time.

**Why it's still correct:** trains on the same edge don't overtake each other, so leaving later never gets you there earlier (the **FIFO property**). That's exactly the condition Dijkstra needs on a time-dependent graph.

### 2. Connection Scan Algorithm (CSA)
Every train hop ("connection") is stored once in an array **sorted by departure time**. A query binary-searches to the start time, then scans forward once:

> For each connection: *am I already on this train, or standing at its station in time?* If yes, does it get me somewhere earlier than before?

It stops as soon as connections depart after the best arrival found at the destination. There's no priority queue and no pointer-chasing: just a linear scan over contiguous memory.

### 3. Pareto routes (round-based CSA)
Round `k` computes the earliest arrival using **at most `k` trains**. Whenever a round reaches the destination strictly earlier than the previous round, that's a new option: one more change buys an earlier arrival. The key line:

```cpp
// You may only BOARD a new train at a station reached using <= k-1 trains
if (enter[c.trip] == -1 && prev[c.from] + change <= c.dep) enter[c.trip] = i;
```

### 4. Minimum change time
Changing trains takes time (default **2 minutes**, `--change 120`). Staying on the same train needs none, and neither does boarding at the start station.

> **Design note:** the station-based Dijkstra keeps only *one* label per station, so it can't tell "still sitting on train X" from "standing on the platform". With change times it can no longer be exact. CSA tracks each trip separately (`enter[trip]`), so it stays exact. Dijkstra is kept as the simple baseline and for differential testing.

### 5. Trie autocomplete
Each trie node stores the ids of all stations passing through it, so `"raj"` → `[Rajiv Chowk, Rajouri Garden]` is one walk down the prefix: `O(prefix length)`. `map<char,int>` children handle spaces and digits in real station names.

---

## Results

Benchmarked on synthetic metro networks from `tools/gen.cpp`, with 1,000 random queries (random stations, departures 06:00–20:00). Machine: Intel Xeon @ 2.3 GHz, `g++ -O2`.

| Network | Connections | Dijkstra | CSA | Speedup | Pareto |
|---|---|---|---|---|---|
| 400 stations, 25 lines | 152,846 | 0.034 ms | 0.020 ms | **1.7×** | 0.36 ms, 1.9 options |
| 2,000 stations, 100 lines | ~670,000 | 0.25 ms | 0.12 ms | **2.0×** | 2.3 ms, 2.1 options |

**What the numbers mean:**
- CSA does *more* work (thousands of connections scanned vs hundreds of stations popped) but is still faster, because a sequential array scan is far more cache-friendly than a binary heap.
- The speedup depends on the network. On an early test network where many stations were unreachable, CSA was **slower**, since with no route to find it scans to the end of the day. Reporting that honestly matters more than one headline number.
- On 65–75% of queries, there was a **real trade-off**: the fastest route needed more changes than another option.

### Complexity

| | Preprocessing | Query |
|---|---|---|
| Dijkstra | `O(C log C)` sort departures per edge | `O((V + E) log V · log D)` |
| CSA | `O(C log C)` sort connections | `O(C)` worst case, usually far less (early exit) |
| Pareto | same as CSA | `O(K · C)` for `K` rounds (trains) |
| Trie | `O(total name length)` | `O(prefix length)` |

`V` stations, `E` station pairs, `C` connections, `D` departures per edge.

---

## Testing

- **37 unit tests** (`tests/test_mock.cpp`) on a hand-checkable 4-station timetable: parsing, GTFS times past midnight, quoted CSV fields, earliest arrival, change times, Pareto options and trie lookups.
- **Differential testing** (`bench/bench.cpp`): Dijkstra and CSA are independent implementations, so they must agree on **every** query. 1000/1000 agree on both networks.
- **Property checks:** the fastest Pareto option must equal CSA; options must be strictly faster as changes increase; every change must leave at least the minimum change time; legs must chain in place and time; adding change time can never make a journey *earlier*.

---

## Build & run

Needs `g++` with C++17. From the repo root, in Git Bash / Linux / macOS:

```bash
bash build.sh        # builds everything, runs unit tests, generates data, runs the benchmark
```

Or step by step:

```bash
g++ -std=c++17 -O2 src/main.cpp -o trainhop
./trainhop --from A --to D --at 08:00                          # earliest arrival (CSA)
./trainhop --from A --to D --at 08:00 --algo pareto            # all trade-offs
./trainhop --from A --to D --at 08:00 --change 360             # 6-minute change time
./trainhop --from al --to de --at 08:00                        # autocomplete
./trainhop --from S1 --to S5 --at 09:00 --data data/synthetic  # bigger network
```

| Option | Default | Meaning |
|---|---|---|
| `--from`, `--to` | required | station id, full name, or a unique prefix |
| `--at` | `08:00` | departure time `HH:MM` |
| `--algo` | `csa` | `csa`, `dijkstra` or `pareto` |
| `--change` | `120` | minimum seconds to change trains |
| `--data` | `data/mock` | folder with `stops.txt` and `stop_times.txt` (GTFS) |

To use real data, unzip any GTFS feed into a folder and pass `--data path/to/folder`.

---

## Project structure

```
src/
  timetable.h   GTFS parser -> sorted connections
  dijkstra.h    time-dependent Dijkstra
  csa.h         Connection Scan Algorithm
  pareto.h      round-based CSA (fastest vs fewest changes)
  trie.h        station-name autocomplete
  main.cpp      command-line interface
tools/gen.cpp   synthetic metro network generator
bench/bench.cpp differential tests + benchmark
tests/test_mock.cpp  unit tests
data/mock/      4-station hand-checkable timetable
```

## Possible next steps
- **RAPTOR**, the round-based algorithm used by production journey planners
- Calendar support (`calendar.txt`: weekday vs weekend service)
- Walking transfers between nearby stations (`transfers.txt`)
