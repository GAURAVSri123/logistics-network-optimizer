#pragma once
#include <chrono>
#include <string>
#include <vector>

// ============================================================
//  Timer Utility
//  Used to measure empirical running time of each algorithm.
//  Assignment requirement: compare algorithm performance.
// ============================================================

class Timer {
public:
    Timer() { reset(); }

    void reset() {
        start_ = std::chrono::high_resolution_clock::now();
    }

    // Returns elapsed time in milliseconds
    double elapsed_ms() const {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::milli>(end - start_).count();
    }

    // Returns elapsed time in microseconds (for fast algorithms)
    double elapsed_us() const {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::micro>(end - start_).count();
    }

private:
    std::chrono::high_resolution_clock::time_point start_;
};

// ============================================================
//  BenchmarkResult
//  Stores timing results for one algorithm across dataset sizes
// ============================================================

struct BenchmarkResult {
    std::string algorithm_name;
    double time_n100;    // ms at n=100
    double time_n1000;   // ms at n=1000
    double time_n10000;  // ms at n=10000

    BenchmarkResult()
        : time_n100(0), time_n1000(0), time_n10000(0) {}
};
