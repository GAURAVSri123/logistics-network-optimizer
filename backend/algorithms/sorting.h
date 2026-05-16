#pragma once
// ============================================================
//  Module 1 — Sorting Algorithms
//  Merge Sort | Quick Sort | Heap Sort
//
//  All three sort a vector<Package> in-place (or return sorted copy).
//  Sort key priority:
//    1. priority DESC  (High=3 first)
//    2. deadline ASC   (earlier deadline first)
//    3. value DESC     (higher value first)
//
//  Each algorithm also populates a vector<SortStep> for
//  step-by-step replay in the frontend.
// ============================================================

#include "../models/package.h"
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>   // measure excution time of code

// ────────────────────────────────────────────────────────────
//  Step trace — one entry per "interesting" algorithm event
// ────────────────────────────────────────────────────────────
struct SortStep {
    int         step;
    std::string action;
    std::string left;    // snapshot of left sub-array names (optional)
    std::string right;   // snapshot of right sub-array names (optional)
};

// ────────────────────────────────────────────────────────────
//  Comparison helper  — returns true if a should come BEFORE b
// ────────────────────────────────────────────────────────────
inline bool pkgLess(const Package& a, const Package& b) {
    if (a.priority != b.priority) return a.priority > b.priority; // DESC
    if (a.deadline != b.deadline) return a.deadline < b.deadline; // ASC
    return a.value > b.value;                                      // DESC
}

// ────────────────────────────────────────────────────────────
//  Result struct returned by every sort function
// ────────────────────────────────────────────────────────────
struct SortResult {
    std::vector<Package>  sorted;
    std::vector<SortStep> steps;
    int    comparisons = 0;
    int    swaps       = 0;
    double timing_ms   = 0.0;
};

// ============================================================
//  1. MERGE SORT
// ============================================================
namespace detail {

inline std::string pkgNames(const std::vector<Package>& v, int lo, int hi) {
    std::string s = "[";
    for (int i = lo; i <= hi; ++i) {
        if (i > lo) s += ", ";
        s += v[i].name;
    }
    return s + "]";
}

inline void merge(std::vector<Package>& arr, int lo, int mid, int hi,
                  std::vector<SortStep>& steps, int& stepNo, int& comps) {
    std::vector<Package> left (arr.begin()+lo,  arr.begin()+mid+1);
    std::vector<Package> right(arr.begin()+mid+1, arr.begin()+hi+1);

    std::string lStr = "[", rStr = "[";
    for (size_t i = 0; i < left.size();  ++i) { if (i) lStr += ", "; lStr += left[i].name;  }
    for (size_t i = 0; i < right.size(); ++i) { if (i) rStr += ", "; rStr += right[i].name; }
    lStr += "]"; rStr += "]";

    steps.push_back({stepNo++,
        "Merging " + lStr + " and " + rStr, lStr, rStr});

    size_t i = 0, j = 0;
    int k = lo;
    while (i < left.size() && j < right.size()) {
        ++comps;
        if (pkgLess(left[i], right[j])) {
            arr[k++] = left[i++];
        } else {
            arr[k++] = right[j++];
        }
    }
    while (i < left.size())  arr[k++] = left[i++];
    while (j < right.size()) arr[k++] = right[j++];
}

inline void mergeSort(std::vector<Package>& arr, int lo, int hi,
                      std::vector<SortStep>& steps, int& stepNo, int& comps) {
    if (lo >= hi) return;
    int mid = lo + (hi - lo) / 2;

    steps.push_back({stepNo++,
        "Split → " + pkgNames(arr,lo,mid) + "  |  " + pkgNames(arr,mid+1,hi),
        pkgNames(arr,lo,mid), pkgNames(arr,mid+1,hi)});

    mergeSort(arr, lo,   mid, steps, stepNo, comps);
    mergeSort(arr, mid+1, hi, steps, stepNo, comps);
    merge(arr, lo, mid, hi, steps, stepNo, comps);
}

} // namespace detail

inline SortResult runMergeSort(std::vector<Package> arr) {
    SortResult res;
    int stepNo = 1;
    auto t0 = std::chrono::high_resolution_clock::now();

    res.steps.push_back({stepNo++,
        "Merge Sort started on " + std::to_string(arr.size()) + " packages", "", ""});

    detail::mergeSort(arr, 0, (int)arr.size()-1, res.steps, stepNo, res.comparisons);

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    res.sorted = arr;
    res.steps.push_back({stepNo++, "Merge Sort complete — " +
        std::to_string(res.comparisons) + " comparisons, " +
        std::to_string(res.timing_ms) + " ms", "", ""});
    return res;
}

// ============================================================
//  2. QUICK SORT
// ============================================================
namespace detail {

inline int partition(std::vector<Package>& arr, int lo, int hi,
                     std::vector<SortStep>& steps, int& stepNo,
                     int& comps, int& swaps) {
    Package pivot = arr[hi];
    steps.push_back({stepNo++,
        "Pivot = " + pivot.name +
        " (priority=" + std::to_string(pivot.priority) +
        ", deadline=" + std::to_string(pivot.deadline) + ")", "", ""});

    int i = lo - 1;
    for (int j = lo; j < hi; ++j) {
        ++comps;
        if (pkgLess(arr[j], pivot)) {
            ++i;
            std::swap(arr[i], arr[j]);
            ++swaps;
            steps.push_back({stepNo++,
                "Swap " + arr[i].name + " ↔ " + arr[j].name +
                " (both before pivot)", "", ""});
        }
    }
    std::swap(arr[i+1], arr[hi]);
    ++swaps;
    steps.push_back({stepNo++,
        "Place pivot " + arr[i+1].name + " at position " +
        std::to_string(i+1), "", ""});
    return i + 1;
}

inline void quickSort(std::vector<Package>& arr, int lo, int hi,
                      std::vector<SortStep>& steps, int& stepNo,
                      int& comps, int& swaps) {
    if (lo >= hi) return;
    int p = partition(arr, lo, hi, steps, stepNo, comps, swaps);
    quickSort(arr, lo,   p-1, steps, stepNo, comps, swaps);
    quickSort(arr, p+1,  hi,  steps, stepNo, comps, swaps);
}

} // namespace detail

inline SortResult runQuickSort(std::vector<Package> arr) {
    SortResult res;
    int stepNo = 1;
    auto t0 = std::chrono::high_resolution_clock::now();

    res.steps.push_back({stepNo++,
        "Quick Sort started on " + std::to_string(arr.size()) + " packages", "", ""});

    detail::quickSort(arr, 0, (int)arr.size()-1,
                      res.steps, stepNo, res.comparisons, res.swaps);

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    res.sorted = arr;
    res.steps.push_back({stepNo++, "Quick Sort complete — " +
        std::to_string(res.comparisons) + " comparisons, " +
        std::to_string(res.swaps) + " swaps, " +
        std::to_string(res.timing_ms) + " ms", "", ""});
    return res;
}

// ============================================================
//  3. HEAP SORT
// ============================================================
namespace detail {

inline void heapify(std::vector<Package>& arr, int n, int i,
                    std::vector<SortStep>& steps, int& stepNo,
                    int& comps, int& swaps) {
    int largest = i;
    int l = 2*i + 1;
    int r = 2*i + 2;

    if (l < n) { ++comps; if (pkgLess(arr[largest], arr[l])) largest = l; }
    if (r < n) { ++comps; if (pkgLess(arr[largest], arr[r])) largest = r; }

    if (largest != i) {
        steps.push_back({stepNo++,
            "Heapify: swap " + arr[i].name + " ↔ " + arr[largest].name, "", ""});
        std::swap(arr[i], arr[largest]);
        ++swaps;
        heapify(arr, n, largest, steps, stepNo, comps, swaps);
    }
}

} // namespace detail

inline SortResult runHeapSort(std::vector<Package> arr) {
    SortResult res;
    int n = (int)arr.size();
    int stepNo = 1;
    auto t0 = std::chrono::high_resolution_clock::now();

    res.steps.push_back({stepNo++,
        "Heap Sort: building max-heap from " + std::to_string(n) + " packages", "", ""});

    // Build max-heap
    for (int i = n/2 - 1; i >= 0; --i)
        detail::heapify(arr, n, i, res.steps, stepNo, res.comparisons, res.swaps);

    res.steps.push_back({stepNo++, "Max-heap built. Extracting elements...", "", ""});

    // Extract one-by-one
    for (int i = n-1; i > 0; --i) {
        res.steps.push_back({stepNo++,
            "Extract root " + arr[0].name + " → place at position " +
            std::to_string(i), "", ""});
        std::swap(arr[0], arr[i]);
        ++res.swaps;
        detail::heapify(arr, i, 0, res.steps, stepNo, res.comparisons, res.swaps);
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    res.sorted = arr;
    res.steps.push_back({stepNo++, "Heap Sort complete — " +
        std::to_string(res.comparisons) + " comparisons, " +
        std::to_string(res.swaps) + " swaps, " +
        std::to_string(res.timing_ms) + " ms", "", ""});
    return res;
}