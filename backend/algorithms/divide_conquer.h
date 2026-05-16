#pragma once
// ============================================================
//  Module 5 — Divide & Conquer
//  1. D&C Merge Sort      — sort packages (with recurrence)
//  2. Closest Pair        — find two nearest delivery stations
//  3. Zone Division       — divide stations into delivery zones
//
//  Master Theorem: T(n) = 2T(n/2) + O(n) → O(n log n)
// ============================================================

#include "../models/package.h"
#include "../algorithms/sorting.h"
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <sstream>

// ────────────────────────────────────────────────────────────
//  Step trace
// ────────────────────────────────────────────────────────────
struct DCStep {
    int         step;
    std::string action;
    std::string phase;    // "DIVIDE" | "CONQUER" | "COMBINE" | "RESULT"
};

// ────────────────────────────────────────────────────────────
//  Point — used for closest pair & zone division
// ────────────────────────────────────────────────────────────
struct Point {
    int         id;
    std::string name;
    std::string state;
    double      x;    // longitude
    double      y;    // latitude
};

inline double euclidean(const Point& a, const Point& b) {
    double dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx*dx + dy*dy);
}

// ============================================================
//  1. D&C MERGE SORT (with Master Theorem annotation)
// ============================================================
struct DCSortResult {
    std::string          algorithm   = "D&C Merge Sort";
    std::vector<Package> sorted;
    std::vector<DCStep>  steps;
    int                  comparisons = 0;
    double               timing_ms   = 0.0;
    std::string          recurrence  = "T(n) = 2T(n/2) + O(n)";
    std::string          complexity  = "O(n log n)";
    int                  depth       = 0;
};

namespace dc_detail {

// Private comparison — avoids clash with pkgLess in sorting.h
inline bool dcPkgLess(const Package& a, const Package& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    if (a.deadline != b.deadline) return a.deadline < b.deadline;
    return a.value > b.value;
}

inline void dcMerge(std::vector<Package>& arr, int lo, int mid, int hi,
                    std::vector<DCStep>& steps, int& stepNo, int& comps) {

    std::vector<Package> L(arr.begin()+lo,    arr.begin()+mid+1);
    std::vector<Package> R(arr.begin()+mid+1,  arr.begin()+hi+1);

    // Build name strings — use int loop to avoid size_t clash
    std::string lNames, rNames;
    for (int ii=0; ii<(int)L.size(); ++ii) { if (ii) lNames+=","; lNames+=L[ii].name; }
    for (int ii=0; ii<(int)R.size(); ++ii) { if (ii) rNames+=","; rNames+=R[ii].name; }

    steps.push_back({stepNo++,
        "COMBINE [" + lNames + "] + [" + rNames + "]", "COMBINE"});

    int i=0, j=0, k=lo;
    int lSize=(int)L.size(), rSize=(int)R.size();

    while (i < lSize && j < rSize) {
        ++comps;
        if (dcPkgLess(L[i], R[j]))
            arr[k++] = L[i++];
        else
            arr[k++] = R[j++];
    }
    while (i < lSize) arr[k++] = L[i++];
    while (j < rSize) arr[k++] = R[j++];
}

inline void dcSort(std::vector<Package>& arr, int lo, int hi, int depth,
                   std::vector<DCStep>& steps, int& stepNo,
                   int& comps, int& maxDepth) {

    if (depth > maxDepth) maxDepth = depth;

    if (lo >= hi) {
        steps.push_back({stepNo++,
            "BASE CASE: [" + arr[lo].name + "] (size=1)", "CONQUER"});
        return;
    }

    int mid = lo + (hi - lo) / 2;

    std::string names;
    for (int i=lo; i<=hi; ++i) { if (i>lo) names+=","; names+=arr[i].name; }

    steps.push_back({stepNo++,
        "DIVIDE [" + names + "] at mid=" + std::to_string(mid - lo),
        "DIVIDE"});

    dcSort(arr, lo,    mid, depth+1, steps, stepNo, comps, maxDepth);
    dcSort(arr, mid+1, hi,  depth+1, steps, stepNo, comps, maxDepth);
    dcMerge(arr, lo, mid, hi, steps, stepNo, comps);
}

} // namespace dc_detail

inline DCSortResult runDCMergeSort(std::vector<Package> arr) {
    DCSortResult res;
    int stepNo=1, maxDepth=0;
    auto t0 = std::chrono::high_resolution_clock::now();

    int n      = (int)arr.size();
    int levels = (n > 1) ? (int)std::ceil(std::log2((double)n)) : 0;

    res.steps.push_back({stepNo++,
        "D&C Merge Sort: n=" + std::to_string(n) +
        " | T(n)=2T(n/2)+O(n) | depth≈" + std::to_string(levels),
        "RESULT"});

    if (n > 0)
        dc_detail::dcSort(arr, 0, n-1, 0, res.steps, stepNo,
                          res.comparisons, maxDepth);

    res.depth  = maxDepth;
    res.sorted = arr;

    res.steps.push_back({stepNo++,
        "COMPLETE: n=" + std::to_string(n) +
        " sorted | depth=" + std::to_string(maxDepth) +
        " | comparisons=" + std::to_string(res.comparisons) +
        " | O(n log n) confirmed",
        "RESULT"});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  2. CLOSEST PAIR OF POINTS (D&C)
//  T(n) = 2T(n/2) + O(n log n) → O(n log² n)
// ============================================================
struct ClosestPairResult {
    std::string         algorithm  = "Closest Pair (D&C)";
    Point               p1, p2;
    double              distance   = 0;
    std::vector<DCStep> steps;
    double              timing_ms  = 0.0;
    std::string         recurrence = "T(n) = 2T(n/2) + O(n log n)";
    std::string         complexity = "O(n log² n)";
};

namespace cp_detail {

inline double bruteForce(const std::vector<Point>& pts, int lo, int hi,
                         Point& best1, Point& best2) {
    double minD = std::numeric_limits<double>::infinity();
    for (int i=lo; i<=hi; ++i)
        for (int j=i+1; j<=hi; ++j) {
            double d = euclidean(pts[i], pts[j]);
            if (d < minD) { minD=d; best1=pts[i]; best2=pts[j]; }
        }
    return minD;
}

inline double stripClosest(std::vector<Point> strip, double d,
                            Point& best1, Point& best2) {
    std::sort(strip.begin(), strip.end(),
        [](const Point& a, const Point& b){ return a.y < b.y; });
    double minD = d;
    for (int i=0; i<(int)strip.size(); ++i)
        for (int j=i+1; j<(int)strip.size() &&
             (strip[j].y - strip[i].y) < minD; ++j) {
            double dist = euclidean(strip[i], strip[j]);
            if (dist < minD) { minD=dist; best1=strip[i]; best2=strip[j]; }
        }
    return minD;
}

inline double closest(std::vector<Point>& pts, int lo, int hi,
                      Point& best1, Point& best2,
                      std::vector<DCStep>& steps, int& stepNo) {
    if (hi - lo + 1 <= 3) {
        steps.push_back({stepNo++,
            "BASE: brute-force on " + std::to_string(hi-lo+1) + " points",
            "CONQUER"});
        return bruteForce(pts, lo, hi, best1, best2);
    }

    int    mid  = (lo + hi) / 2;
    double midX = pts[mid].x;

    steps.push_back({stepNo++,
        "DIVIDE at lng=" + std::to_string(midX).substr(0,6) +
        " | left="  + std::to_string(mid-lo+1) +
        " right=" + std::to_string(hi-mid),
        "DIVIDE"});

    Point  l1, l2, r1, r2;
    double dL = closest(pts, lo,    mid, l1, l2, steps, stepNo);
    double dR = closest(pts, mid+1, hi,  r1, r2, steps, stepNo);

    double d; Point b1, b2;
    if (dL < dR) { d=dL; b1=l1; b2=l2; }
    else         { d=dR; b1=r1; b2=r2; }

    steps.push_back({stepNo++,
        "COMBINE: min(left≈" + std::to_string((int)(dL*111)) +
        "km, right≈" + std::to_string((int)(dR*111)) + "km)",
        "COMBINE"});

    std::vector<Point> strip;
    for (int i=lo; i<=hi; ++i)
        if (std::abs(pts[i].x - midX) < d)
            strip.push_back(pts[i]);

    Point  s1=b1, s2=b2;
    double dS = stripClosest(strip, d, s1, s2);
    if (dS < d) { d=dS; b1=s1; b2=s2; }

    best1=b1; best2=b2;
    return d;
}

} // namespace cp_detail

inline ClosestPairResult runClosestPair(std::vector<Point> pts) {
    ClosestPairResult res;
    int stepNo = 1;
    auto t0 = std::chrono::high_resolution_clock::now();

    int n = (int)pts.size();
    res.steps.push_back({stepNo++,
        "Closest Pair D&C: n=" + std::to_string(n) +
        " stations | T(n)=2T(n/2)+O(n log n)",
        "RESULT"});

    std::sort(pts.begin(), pts.end(),
        [](const Point& a, const Point& b){ return a.x < b.x; });

    Point  best1=pts[0], best2=pts[1];
    double dist = cp_detail::closest(pts, 0, n-1,
                                     best1, best2, res.steps, stepNo);
    double km = dist * 111.0;
    res.p1=best1; res.p2=best2; res.distance=km;

    res.steps.push_back({stepNo++,
        "RESULT: Closest = " + best1.name + " & " + best2.name +
        " | distance ≈ " + std::to_string((int)km) + " km",
        "RESULT"});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  3. ZONE DIVISION (D&C)
//  T(n) = 2T(n/2) + O(n) → O(n log n)
// ============================================================
struct Zone {
    int                id;
    std::string        name;
    std::vector<Point> stations;
    double             min_lat, max_lat;
    double             min_lng, max_lng;
};

struct ZoneDivisionResult {
    std::string         algorithm  = "Zone Division (D&C)";
    std::vector<Zone>   zones;
    std::vector<DCStep> steps;
    double              timing_ms  = 0.0;
    std::string         recurrence = "T(n) = 2T(n/2) + O(n)";
    std::string         complexity = "O(n log n)";
    int                 num_zones  = 0;
};

namespace zone_detail {

static int zoneIdCounter = 0;

inline void divide(std::vector<Point> pts, int depth, int maxDepth,
                   double minLat, double maxLat,
                   double minLng, double maxLng,
                   std::vector<Zone>& zones,
                   std::vector<DCStep>& steps, int& stepNo,
                   const std::string& zoneName) {
    if (pts.empty()) return;

    if (depth >= maxDepth || (int)pts.size() <= 2) {
        Zone z;
        z.id=zoneIdCounter++; z.name=zoneName; z.stations=pts;
        z.min_lat=minLat; z.max_lat=maxLat;
        z.min_lng=minLng; z.max_lng=maxLng;
        zones.push_back(z);

        std::string stNames;
        for (int i=0; i<(int)pts.size(); ++i) {
            if (i) stNames+=", ";
            stNames+=pts[i].name;
        }
        steps.push_back({stepNo++,
            "ZONE " + zoneName + ": [" + stNames + "]", "CONQUER"});
        return;
    }

    double latSpan  = maxLat - minLat;
    double lngSpan  = maxLng - minLng;
    bool   splitLat = (latSpan >= lngSpan);

    if (splitLat) {
        std::sort(pts.begin(), pts.end(),
            [](const Point& a, const Point& b){ return a.y < b.y; });
        double medLat = pts[pts.size()/2].y;
        steps.push_back({stepNo++,
            "DIVIDE " + zoneName +
            " by lat=" + std::to_string(medLat).substr(0,6) +
            " | " + std::to_string(pts.size()) + " stations", "DIVIDE"});
        std::vector<Point> south, north;
        for (const auto& p : pts)
            (p.y < medLat ? south : north).push_back(p);
        divide(south, depth+1, maxDepth, minLat, medLat,
               minLng, maxLng, zones, steps, stepNo, zoneName+"S");
        divide(north, depth+1, maxDepth, medLat, maxLat,
               minLng, maxLng, zones, steps, stepNo, zoneName+"N");
    } else {
        std::sort(pts.begin(), pts.end(),
            [](const Point& a, const Point& b){ return a.x < b.x; });
        double medLng = pts[pts.size()/2].x;
        steps.push_back({stepNo++,
            "DIVIDE " + zoneName +
            " by lng=" + std::to_string(medLng).substr(0,6) +
            " | " + std::to_string(pts.size()) + " stations", "DIVIDE"});
        std::vector<Point> west, east;
        for (const auto& p : pts)
            (p.x < medLng ? west : east).push_back(p);
        divide(west, depth+1, maxDepth, minLat, maxLat,
               minLng, medLng, zones, steps, stepNo, zoneName+"W");
        divide(east, depth+1, maxDepth, minLat, maxLat,
               medLng, maxLng, zones, steps, stepNo, zoneName+"E");
    }
}

} // namespace zone_detail

inline ZoneDivisionResult runZoneDivision(
    std::vector<Point> pts, int numZones)
{
    ZoneDivisionResult res;
    int stepNo = 1;
    auto t0 = std::chrono::high_resolution_clock::now();
    zone_detail::zoneIdCounter = 0;

    int n        = (int)pts.size();
    int maxDepth = (int)std::ceil(std::log2((double)numZones));

    res.steps.push_back({stepNo++,
        "Zone Division D&C: " + std::to_string(n) +
        " stations → " + std::to_string(numZones) +
        " zones | depth=" + std::to_string(maxDepth),
        "RESULT"});

    double minLat=90,maxLat=-90,minLng=180,maxLng=-180;
    for (const auto& p : pts) {
        minLat=std::min(minLat,p.y); maxLat=std::max(maxLat,p.y);
        minLng=std::min(minLng,p.x); maxLng=std::max(maxLng,p.x);
    }

    zone_detail::divide(pts, 0, maxDepth, minLat, maxLat, minLng, maxLng,
                        res.zones, res.steps, stepNo, "ROOT");

    res.num_zones = (int)res.zones.size();
    res.steps.push_back({stepNo++,
        "Division complete: " + std::to_string(res.num_zones) +
        " delivery zones | O(n log n)",
        "RESULT"});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  BENCHMARK — real timings at n=100, 1000, 10000
// ============================================================
struct BenchmarkResult {
    struct AlgoTiming {
        double n100   = 0;
        double n1000  = 0;
        double n10000 = 0;
    };
    AlgoTiming merge_sort;
    AlgoTiming quick_sort;
    AlgoTiming heap_sort;
    AlgoTiming dc_merge;
};

inline std::vector<Package> makeBenchPackages(int n) {
    std::vector<Package> pkgs;
    pkgs.reserve(n);
    for (int i=0; i<n; ++i) {
        Package p;
        p.id       = i;
        p.name     = "P" + std::to_string(i);
        p.weight   = (double)((i*7+3)  % 20 + 1);
        p.value    = (double)((i*13+7) % 100 + 1);
        p.deadline = (i*11+5) % 24 + 1;
        p.priority = (i % 3) + 1;
        pkgs.push_back(p);
    }
    return pkgs;
}

inline BenchmarkResult runBenchmark() {
    BenchmarkResult res;
    for (int n : {100, 1000, 10000}) {
        auto pkgs = makeBenchPackages(n);
        auto r1   = runMergeSort(pkgs);
        auto r2   = runQuickSort(pkgs);
        auto r3   = runHeapSort(pkgs);
        auto r4   = runDCMergeSort(pkgs);

        if (n==100) {
            res.merge_sort.n100=r1.timing_ms; res.quick_sort.n100=r2.timing_ms;
            res.heap_sort.n100=r3.timing_ms;  res.dc_merge.n100=r4.timing_ms;
        }
        if (n==1000) {
            res.merge_sort.n1000=r1.timing_ms; res.quick_sort.n1000=r2.timing_ms;
            res.heap_sort.n1000=r3.timing_ms;  res.dc_merge.n1000=r4.timing_ms;
        }
        if (n==10000) {
            res.merge_sort.n10000=r1.timing_ms; res.quick_sort.n10000=r2.timing_ms;
            res.heap_sort.n10000=r3.timing_ms;  res.dc_merge.n10000=r4.timing_ms;
        }
    }
    return res;
}