#pragma once
// ============================================================
//  Module 3 — Greedy Algorithms
//  1. Activity Selection   (maximize non-overlapping deliveries)
//  2. Fractional Knapsack  (maximize value within weight limit)
//  3. Job Scheduling       (maximize value with deadlines)
//
//  All operate on Package objects.
//  Sort key and greedy choice differ per algorithm.
// ============================================================

#include "../models/package.h"
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <numeric>

// ────────────────────────────────────────────────────────────
//  Step trace
// ────────────────────────────────────────────────────────────
struct GreedyStep {
    int         step;
    std::string action;
    std::string decision;   // "SELECT" | "REJECT" | "PARTIAL"
    std::string pkg_name;
    double      running_value  = 0;
    double      running_weight = 0;
};

// ────────────────────────────────────────────────────────────
//  Result
// ────────────────────────────────────────────────────────────
struct GreedyResult {
    std::string              algorithm;
    std::vector<Package>     selected;
    std::vector<Package>     rejected;
    double                   total_value  = 0;
    double                   total_weight = 0;
    double                   capacity     = 0;
    std::vector<GreedyStep>  steps;
    double                   timing_ms    = 0.0;
    // For fractional knapsack — partial package info
    std::string              partial_note;
};

// ============================================================
//  1. ACTIVITY SELECTION
//  Treat each package as an "activity" with start=0, end=deadline
//  Greedily pick packages with earliest deadline that don't
//  conflict (here: fit within total vehicle capacity)
//  Classic variant: sort by deadline ASC, pick if weight fits
// ============================================================
inline GreedyResult runActivitySelection(
    std::vector<Package> pkgs, double capacity)
{
    GreedyResult res;
    res.algorithm = "Activity Selection";
    res.capacity  = capacity;
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    // Sort by deadline ASC (earliest deadline first)
    std::sort(pkgs.begin(), pkgs.end(),
        [](const Package& a, const Package& b){
            return a.deadline < b.deadline;
        });

    res.steps.push_back({stepNo++,
        "Activity Selection: sort " + std::to_string(pkgs.size()) +
        " packages by deadline ASC", "", "", 0, 0});

    double usedWeight = 0;

    for (const auto& p : pkgs) {
        std::string reason;
        if (usedWeight + p.weight <= capacity) {
            res.selected.push_back(p);
            usedWeight       += p.weight;
            res.total_weight  = usedWeight;
            res.total_value  += p.value;
            res.steps.push_back({stepNo++,
                "SELECT " + p.name +
                " | deadline=" + std::to_string(p.deadline) + "h" +
                " | weight=" + std::to_string(p.weight) + "kg" +
                " | used=" + std::to_string(usedWeight) + "/" +
                std::to_string(capacity) + "kg",
                "SELECT", p.name, res.total_value, res.total_weight});
        } else {
            res.rejected.push_back(p);
            res.steps.push_back({stepNo++,
                "REJECT " + p.name +
                " | would exceed capacity (" +
                std::to_string(usedWeight + p.weight) + " > " +
                std::to_string(capacity) + "kg)",
                "REJECT", p.name, res.total_value, res.total_weight});
        }
    }

    res.steps.push_back({stepNo++,
        "Activity Selection complete: " +
        std::to_string(res.selected.size()) + " selected, " +
        std::to_string(res.rejected.size()) + " rejected | " +
        "total value=" + std::to_string(res.total_value),
        "", "", res.total_value, res.total_weight});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  2. FRACTIONAL KNAPSACK
//  Sort by value/weight ratio DESC
//  Take as much of each package as possible
//  (fractional amounts allowed — simulates bulk/fluid cargo)
// ============================================================

// Extended package for fractional result
struct FractionalItem {
    Package pkg;
    double  fraction;      // 0.0 – 1.0
    double  taken_weight;
    double  taken_value;
};

struct FractionalResult : public GreedyResult {
    std::vector<FractionalItem> items;  // all items with fraction info
};

inline FractionalResult runFractionalKnapsack(
    std::vector<Package> pkgs, double capacity)
{
    FractionalResult res;
    res.algorithm = "Fractional Knapsack";
    res.capacity  = capacity;
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    // Sort by value/weight ratio DESC
    std::sort(pkgs.begin(), pkgs.end(),
        [](const Package& a, const Package& b){
            double ra = (a.weight > 0) ? a.value / a.weight : 0;
            double rb = (b.weight > 0) ? b.value / b.weight : 0;
            return ra > rb;
        });

    res.steps.push_back({stepNo++,
        "Fractional Knapsack: sort by value/weight ratio DESC | capacity=" +
        std::to_string(capacity) + "kg", "", "", 0, 0});

    // Log ratio table
    for (const auto& p : pkgs) {
        double ratio = (p.weight > 0) ? p.value / p.weight : 0;
        res.steps.push_back({stepNo++,
            p.name + " | value=" + std::to_string((int)p.value) +
            " weight=" + std::to_string(p.weight) + "kg" +
            " ratio=" + std::to_string(ratio).substr(0,5),
            "", p.name, 0, 0});
    }

    double remaining = capacity;

    for (const auto& p : pkgs) {
        if (remaining <= 0) {
            // Knapsack full
            FractionalItem fi{p, 0.0, 0.0, 0.0};
            res.items.push_back(fi);
            res.rejected.push_back(p);
            res.steps.push_back({stepNo++,
                "SKIP " + p.name + " — knapsack full",
                "REJECT", p.name, res.total_value, res.total_weight});
            continue;
        }

        if (p.weight <= remaining) {
            // Take full package
            FractionalItem fi{p, 1.0, p.weight, p.value};
            res.items.push_back(fi);
            res.selected.push_back(p);
            remaining        -= p.weight;
            res.total_weight += p.weight;
            res.total_value  += p.value;
            res.steps.push_back({stepNo++,
                "TAKE FULL " + p.name +
                " (" + std::to_string(p.weight) + "kg)" +
                " | remaining=" + std::to_string(remaining) + "kg",
                "SELECT", p.name, res.total_value, res.total_weight});
        } else {
            // Take fraction
            double frac        = remaining / p.weight;
            double takenVal    = frac * p.value;
            double takenWeight = remaining;

            FractionalItem fi{p, frac, takenWeight, takenVal};
            res.items.push_back(fi);

            // Add partial to selected
            Package partial = p;
            partial.name   += " (" + std::to_string((int)(frac*100)) + "%)";
            partial.weight  = takenWeight;
            partial.value   = takenVal;
            res.selected.push_back(partial);

            res.total_weight += takenWeight;
            res.total_value  += takenVal;
            remaining         = 0;

            res.steps.push_back({stepNo++,
                "PARTIAL " + p.name +
                " — take " + std::to_string((int)(frac*100)) + "%" +
                " (" + std::to_string(takenWeight) + "kg, val=" +
                std::to_string(takenVal) + ")",
                "PARTIAL", p.name, res.total_value, res.total_weight});

            res.partial_note = "Fractional take: " + p.name +
                " — " + std::to_string((int)(frac*100)) + "% loaded";
        }
    }

    res.steps.push_back({stepNo++,
        "Fractional Knapsack complete | total_value=" +
        std::to_string(res.total_value) +
        " total_weight=" + std::to_string(res.total_weight) + "kg",
        "", "", res.total_value, res.total_weight});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  3. JOB SCHEDULING (Deadline-based)
//  Each package = job with deadline (time slots)
//  Greedy: sort by value DESC, schedule each job in latest
//  available slot ≤ deadline
//  Maximizes total value within time-slot constraints
// ============================================================
inline GreedyResult runJobScheduling(
    std::vector<Package> pkgs, double /*capacity*/)
{
    GreedyResult res;
    res.algorithm = "Job Scheduling";
    res.capacity  = 0;   // not capacity-based
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    // Find max deadline
    int maxDeadline = 0;
    for (const auto& p : pkgs)
        if (p.deadline > maxDeadline) maxDeadline = p.deadline;

    // Sort by value DESC
    std::sort(pkgs.begin(), pkgs.end(),
        [](const Package& a, const Package& b){
            return a.value > b.value;
        });

    res.steps.push_back({stepNo++,
        "Job Scheduling: sort " + std::to_string(pkgs.size()) +
        " packages by value DESC | max_deadline=" +
        std::to_string(maxDeadline) + "h", "", "", 0, 0});

    // Time slot array — slot[i] = package id (-1 = free)
    std::vector<int> slot(maxDeadline + 1, -1);

    for (const auto& p : pkgs) {
        // Find latest free slot ≤ deadline
        int freeSlot = -1;
        for (int t = std::min(p.deadline, maxDeadline); t >= 1; --t) {
            if (slot[t] == -1) {
                freeSlot = t;
                break;
            }
        }

        if (freeSlot != -1) {
            slot[freeSlot] = p.id;
            res.selected.push_back(p);
            res.total_value  += p.value;
            res.total_weight += p.weight;
            res.steps.push_back({stepNo++,
                "SCHEDULE " + p.name +
                " → slot " + std::to_string(freeSlot) +
                "h | value=" + std::to_string((int)p.value),
                "SELECT", p.name, res.total_value, res.total_weight});
        } else {
            res.rejected.push_back(p);
            res.steps.push_back({stepNo++,
                "REJECT " + p.name +
                " — no free slot ≤ deadline " +
                std::to_string(p.deadline) + "h",
                "REJECT", p.name, res.total_value, res.total_weight});
        }
    }

    // Show final schedule
    res.steps.push_back({stepNo++,
        "Schedule: " + std::to_string(res.selected.size()) +
        " jobs scheduled | total value=" +
        std::to_string(res.total_value),
        "", "", res.total_value, res.total_weight});

    // Show time slots
    for (int t = 1; t <= maxDeadline; ++t) {
        if (slot[t] != -1) {
            // Find package name
            std::string pname = "pkg#" + std::to_string(slot[t]);
            for (const auto& p : pkgs)
                if (p.id == slot[t]) { pname = p.name; break; }
            res.steps.push_back({stepNo++,
                "Slot " + std::to_string(t) + "h → " + pname,
                "", pname, res.total_value, res.total_weight});
        } else {
            res.steps.push_back({stepNo++,
                "Slot " + std::to_string(t) + "h → (empty)",
                "", "", res.total_value, res.total_weight});
        }
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}