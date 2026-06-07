#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include <climits>
#include <iomanip>

const int INF = INT_MAX / 2; // Avoid overflow on addition

// Partition rows evenly among threads
// Each thread processes a range of rows [start, end) for a given k
void parallelRelax(std::vector<std::vector<int>>& dist, int k, int start, int end, int V) {
    for (int i = start; i < end; ++i) {
        for (int j = 0; j < V; ++j) {
            if (dist[i][k] != INF && dist[k][j] != INF) {
                int newDist = dist[i][k] + dist[k][j];
                if (newDist < dist[i][j]) {
                    dist[i][j] = newDist;
                }
            }
        }
    }
}

// Floyd-Warshall with std::thread parallelism (MapReduce-inspired)
// Map phase  : each thread relaxes its row partition through vertex k
// Reduce phase: implicit — threads write directly to non-overlapping rows (no mutex needed)
void floydWarshall(std::vector<std::vector<int>>& dist, int V, int numThreads) {
    for (int k = 0; k < V; ++k) {
        std::vector<std::thread> threads;
        int chunkSize = (V + numThreads - 1) / numThreads;

        for (int t = 0; t < numThreads; ++t) {
            int start = t * chunkSize;
            int end   = std::min(start + chunkSize, V);
            if (start >= V) break;
            threads.emplace_back(parallelRelax, std::ref(dist), k, start, end, V);
        }

        for (auto& th : threads) th.join();
    }
}

void printMatrix(const std::vector<std::vector<int>>& dist, int V) {
    std::cout << "\nShortest path matrix:\n";
    for (int i = 0; i < V; ++i) {
        for (int j = 0; j < V; ++j) {
            if (dist[i][j] == INF)
                std::cout << std::setw(5) << "-1";
            else
                std::cout << std::setw(5) << dist[i][j];
        }
        std::cout << "\n";
    }
}

int main() {
    int V;
    std::cout << "Enter number of vertices: ";
    std::cin >> V;

    std::vector<std::vector<int>> dist(V, std::vector<int>(V, INF));

    std::cout << "Enter adjacency matrix (-1 for no edge):\n";
    for (int i = 0; i < V; ++i) {
        for (int j = 0; j < V; ++j) {
            int w;
            std::cin >> w;
            if (i == j)
                dist[i][j] = 0;
            else if (w != -1)
                dist[i][j] = w;
            // else remains INF
        }
    }

    // Benchmark across thread counts
    int maxThreads = std::thread::hardware_concurrency();
    if (maxThreads == 0) maxThreads = 4;

    std::cout << "\nBenchmarking thread-count vs runtime:\n";
    std::cout << std::left << std::setw(12) << "Threads" << "Time (ms)\n";
    std::cout << std::string(22, '-') << "\n";

    std::vector<std::vector<int>> result;

    for (int t = 1; t <= maxThreads; t *= 2) {
        // Fresh copy for each run
        std::vector<std::vector<int>> distCopy = dist;

        auto start = std::chrono::high_resolution_clock::now();
        floydWarshall(distCopy, V, t);
        auto end = std::chrono::high_resolution_clock::now();

        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        std::cout << std::left << std::setw(12) << t << ms << "\n";

        if (t == 1 || t == maxThreads) result = distCopy;
    }

    printMatrix(result, V);
    return 0;
}
