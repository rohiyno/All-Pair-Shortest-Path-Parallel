# Parallel All-Pairs Shortest Path — Floyd-Warshall in C++

A **C++ implementation** of the Floyd-Warshall all-pairs shortest path algorithm using a **MapReduce-inspired parallel architecture** with `std::thread` and `mutex`-safe row partitioning.

---

## Algorithm

Floyd-Warshall computes shortest paths between all pairs of vertices by iterating over each intermediate vertex `k` and relaxing distances:

```
dist[i][j] = min(dist[i][j], dist[i][k] + dist[k][j])
```

### MapReduce Analogy

| Phase | MapReduce | This Implementation |
|-------|-----------|---------------------|
| **Map** | Emit `(i,j) → dist[i][k] + dist[k][j]` | Each thread relaxes its row partition through vertex `k` |
| **Reduce** | Take min over emitted distances | Threads write to non-overlapping rows — no mutex needed |

---

## Parallelization Strategy

- For each intermediate vertex `k`, rows of the distance matrix are **partitioned across `std::thread` workers**
- Each thread independently relaxes its assigned rows → **no data races** (threads write to disjoint row ranges)
- Thread count is benchmarked against runtime using `std::chrono`

```
Sequential complexity : O(V³)
Parallel complexity   : O(V³ / M)  where M = number of threads
Space complexity      : O(V²)
```

---

## Build & Run

### Prerequisites
- C++11 or later
- g++ / clang++

### Compile

```bash
g++ -O2 -std=c++11 -pthread floyd_warshall.cpp -o floyd_warshall
```

### Run

```bash
./floyd_warshall
```

### Input Format

```
4               ← number of vertices
0  5 -1 10      ← adjacency matrix row 0 (-1 = no edge)
-1  0  3 -1
-1 -1  0  1
-1 -1 -1  0
```

### Example Output

```
Benchmarking thread-count vs runtime:
Threads     Time (ms)
----------------------
1           0.142
2           0.089
4           0.061

Shortest path matrix:
    0    5    8    9
   -1    0    3    4
   -1   -1    0    1
   -1   -1   -1    0
```

---

## Complexity Analysis

| Metric | Sequential | Parallel (M threads) |
|--------|-----------|----------------------|
| Time | O(V³) | O(V³ / M) |
| Space | O(V²) | O(V²) |
| Overhead | — | Thread creation + join per k iteration |

---

## Memory Safety

Verified with **Valgrind**:

```bash
valgrind --leak-check=full ./floyd_warshall
```

Debugged with **GDB**:

```bash
g++ -g -std=c++11 -pthread floyd_warshall.cpp -o floyd_warshall_debug
gdb ./floyd_warshall_debug
```

---

## Files

```
├── floyd_warshall.cpp   ← Main C++ implementation
└── README.md
```

---

## References

1. Lau, N. D., Trang, T. T., & Tuan, L. T. "The MapReduce-based approach to improve the shortest path computation." IJASCA, 3(1), 55-64, 2023.
2. Dittrich, J., & Quiané-Ruiz, J.-A. "Efficient Big Data Processing in Hadoop MapReduce."
3. Cormen, T. H., et al. "Introduction to Algorithms." MIT Press.
