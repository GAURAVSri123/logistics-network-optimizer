#pragma once
// ============================================================
//  Module 4 — Dynamic Programming
//  1. 0/1 Knapsack      — optimal package selection
//  2. Floyd-Warshall    — all-pairs shortest path
//  3. Multi-Stage DP    — optimal cost through delivery stages
// ============================================================

#include "../models/package.h"
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <limits>
#include <sstream>

// ────────────────────────────────────────────────────────────
//  Step trace
// ────────────────────────────────────────────────────────────
struct DPStep {
    int         step;
    std::string action;
    std::string highlight;   // e.g. "cell(2,5)" for table highlight
};

// ============================================================
//  1. 0/1 KNAPSACK DP
// ============================================================
struct KnapsackResult {
    std::string              algorithm  = "0/1 Knapsack DP";
    int                      dp_value   = 0;
    double                   greedy_value = 0;
    std::vector<Package>     dp_selected;
    std::vector<Package>     greedy_selected;
    std::vector<std::vector<int>> dp_table;   // rows=items, cols=weight
    std::vector<DPStep>      steps;
    double                   timing_ms  = 0.0;
    std::string              verdict;   // "DP optimal" or "Both equal"
};

inline KnapsackResult runKnapsack(
    std::vector<Package> pkgs, int capacity)
{
    KnapsackResult res;
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;
    int n = (int)pkgs.size();

    // Cap capacity for table display (avoid huge tables)
    int cap = std::min(capacity, 50);

    res.steps.push_back({stepNo++,
        "0/1 Knapsack: " + std::to_string(n) +
        " packages, capacity=" + std::to_string(capacity) + "kg", ""});

    // ── Build DP table ────────────────────────────────────────
    // dp[i][w] = max value using first i items, weight limit w
    std::vector<std::vector<int>> dp(n+1, std::vector<int>(cap+1, 0));

    for (int i = 1; i <= n; ++i) {
        int    w = (int)pkgs[i-1].weight;
        int    v = (int)pkgs[i-1].value;
        for (int ww = 0; ww <= cap; ++ww) {
            if (w > ww) {
                dp[i][ww] = dp[i-1][ww];
            } else {
                dp[i][ww] = std::max(dp[i-1][ww], dp[i-1][ww-w] + v);
            }
        }
        res.steps.push_back({stepNo++,
            "Process item " + std::to_string(i) +
            ": " + pkgs[i-1].name +
            " (w=" + std::to_string(w) +
            ", v=" + std::to_string(v) + ")",
            "row(" + std::to_string(i) + ")"});
    }

    res.dp_value = dp[n][cap];
    res.dp_table = dp;

    // ── Traceback selected items ──────────────────────────────
    int ww = cap;
    for (int i = n; i >= 1; --i) {
        if (dp[i][ww] != dp[i-1][ww]) {
            res.dp_selected.push_back(pkgs[i-1]);
            ww -= (int)pkgs[i-1].weight;
            res.steps.push_back({stepNo++,
                "Traceback: SELECT " + pkgs[i-1].name +
                " (remaining_cap=" + std::to_string(ww) + ")",
                "row(" + std::to_string(i) + ")"});
        }
    }
    std::reverse(res.dp_selected.begin(), res.dp_selected.end());

    // ── Greedy comparison (value/weight ratio) ────────────────
    res.steps.push_back({stepNo++,
        "Running Greedy (ratio) for comparison...", ""});

    std::vector<Package> sorted = pkgs;
    std::sort(sorted.begin(), sorted.end(),
        [](const Package& a, const Package& b){
            double ra = a.weight>0 ? a.value/a.weight : 0;
            double rb = b.weight>0 ? b.value/b.weight : 0;
            return ra > rb;
        });

    double greedyCap = cap;
    for (const auto& p : sorted) {
        if (p.weight <= greedyCap) {
            res.greedy_selected.push_back(p);
            res.greedy_value += p.value;
            greedyCap        -= p.weight;
        }
    }

    // ── Verdict ───────────────────────────────────────────────
    if (res.dp_value > (int)res.greedy_value)
        res.verdict = "DP beats Greedy by " +
            std::to_string(res.dp_value - (int)res.greedy_value) + " value units";
    else if (res.dp_value == (int)res.greedy_value)
        res.verdict = "Both achieve same optimal value";
    else
        res.verdict = "Equal result on this input";

    res.steps.push_back({stepNo++,
        "Result: DP=" + std::to_string(res.dp_value) +
        " | Greedy=" + std::to_string((int)res.greedy_value) +
        " | " + res.verdict, ""});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  2. FLOYD-WARSHALL  (all-pairs shortest path)
//  Input: n×n adjacency matrix (0 = no edge, except diagonal)
//  Returns: dist matrix + path reconstruction + steps
// ============================================================
struct FloydResult {
    std::string                        algorithm = "Floyd-Warshall";
    int                                n         = 0;
    std::vector<std::vector<double>>   dist;     // final distance matrix
    std::vector<std::vector<int>>      next;     // for path reconstruction
    std::vector<std::string>           node_names;
    std::vector<DPStep>                steps;
    double                             timing_ms = 0.0;
    bool                               has_negative_cycle = false;
    // Shortest pair found
    int    best_src = 0, best_dst = 0;
    double best_dist = 0;
};

inline FloydResult runFloydWarshall(
    const std::vector<std::string>& names,
    std::vector<std::vector<double>> adjMatrix)
{
    FloydResult res;
    res.algorithm  = "Floyd-Warshall";
    res.n          = (int)names.size();
    res.node_names = names;
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;
    const double INF = std::numeric_limits<double>::infinity();

    int n = res.n;
    res.dist = adjMatrix;
    res.next.assign(n, std::vector<int>(n, -1));

    // Init next matrix
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (i != j && res.dist[i][j] < INF)
                res.next[i][j] = j;

    res.steps.push_back({stepNo++,
        "Floyd-Warshall: all-pairs shortest path on " +
        std::to_string(n) + " cities", ""});

    // Main DP
    for (int k = 0; k < n; ++k) {
        int updated = 0;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                if (res.dist[i][k] < INF && res.dist[k][j] < INF) {
                    double newDist = res.dist[i][k] + res.dist[k][j];
                    if (newDist < res.dist[i][j]) {
                        res.dist[i][j] = newDist;
                        res.next[i][j] = res.next[i][k];
                        ++updated;
                    }
                }
            }
        }
        res.steps.push_back({stepNo++,
            "Intermediate via " + names[k] +
            ": " + std::to_string(updated) + " paths improved",
            "col(" + std::to_string(k) + ")"});
    }

    // Check negative cycles
    for (int i = 0; i < n; ++i) {
        if (res.dist[i][i] < 0) {
            res.has_negative_cycle = true;
            res.steps.push_back({stepNo++,
                "WARNING: Negative cycle detected at node " + names[i], ""});
        }
    }

    // Find best (shortest non-zero) pair
    res.best_dist = INF;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (i != j && res.dist[i][j] < res.best_dist) {
                res.best_dist = res.dist[i][j];
                res.best_src  = i;
                res.best_dst  = j;
            }

    res.steps.push_back({stepNo++,
        "All-pairs complete. Shortest connection: " +
        names[res.best_src] + " → " + names[res.best_dst] +
        " = " + std::to_string((int)res.best_dist) + " km", ""});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ────────────────────────────────────────────────────────────
//  Path reconstruction helper for Floyd-Warshall
// ────────────────────────────────────────────────────────────
inline std::vector<int> floydPath(
    const FloydResult& res, int src, int dst)
{
    if (res.next[src][dst] == -1) return {};
    std::vector<int> path;
    path.push_back(src);
    int cur = src;
    while (cur != dst) {
        cur = res.next[cur][dst];
        path.push_back(cur);
        if ((int)path.size() > res.n + 1) break; // cycle guard
    }
    return path;
}

// ============================================================
//  3. MULTI-STAGE DP
//  Delivery network divided into stages (zones):
//  Stage 0 (source) → Stage 1 → Stage 2 → Stage 3 (dest)
//  Each stage has delivery nodes with costs between them.
//  DP finds minimum cost path from source to destination.
// ============================================================

struct MSNode {
    int         id;
    int         stage;
    std::string name;
};

struct MSEdge {
    int    from;
    int    to;
    double cost;
};

struct MultiStageResult {
    std::string          algorithm = "Multi-Stage DP";
    double               min_cost  = 0;
    std::vector<int>     path;         // node ids
    std::vector<std::string> path_names;
    std::vector<DPStep>  steps;
    double               timing_ms = 0.0;
    int                  num_stages = 0;
};

inline MultiStageResult runMultiStageDP(
    const std::vector<MSNode>& nodes,
    const std::vector<MSEdge>& edges,
    int src, int dst)
{
    MultiStageResult res;
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;
    int n = (int)nodes.size();
    const double INF = std::numeric_limits<double>::infinity();

    // Find number of stages
    int maxStage = 0;
    for (const auto& nd : nodes)
        if (nd.stage > maxStage) maxStage = nd.stage;
    res.num_stages = maxStage + 1;

    res.steps.push_back({stepNo++,
        "Multi-Stage DP: " + std::to_string(n) +
        " nodes across " + std::to_string(res.num_stages) +
        " stages", ""});

    // Build adjacency: adj[u] = {v, cost}
    std::vector<std::vector<std::pair<int,double>>> adj(n);
    for (const auto& e : edges)
        adj[e.from].push_back({e.to, e.cost});

    // cost[i] = min cost to reach dst from node i
    std::vector<double> cost(n, INF);
    std::vector<int>    nxt(n, -1);
    cost[dst] = 0;

    // Process stages right to left
    for (int stage = maxStage-1; stage >= 0; --stage) {
        for (const auto& u : nodes) {
            if (u.stage != stage) continue;
            for (auto [v, w] : adj[u.id]) {
                if (cost[v] < INF && w + cost[v] < cost[u.id]) {
                    cost[u.id] = w + cost[v];
                    nxt[u.id]  = v;
                    res.steps.push_back({stepNo++,
                        "Stage " + std::to_string(stage) +
                        ": " + u.name + " → " + nodes[v].name +
                        " cost=" + std::to_string((int)w) +
                        " total=" + std::to_string((int)cost[u.id]),
                        "stage(" + std::to_string(stage) + ")"});
                }
            }
        }
    }

    res.min_cost = cost[src];

    // Trace path
    int cur = src;
    while (cur != -1) {
        res.path.push_back(cur);
        res.path_names.push_back(nodes[cur].name);
        if (cur == dst) break;
        cur = nxt[cur];
        if ((int)res.path.size() > n + 1) break;
    }

    std::string pathStr;
    for (size_t i = 0; i < res.path_names.size(); ++i) {
        if (i) pathStr += " → ";
        pathStr += res.path_names[i];
    }

    res.steps.push_back({stepNo++,
        "Optimal path: " + pathStr +
        " | min cost = " + std::to_string((int)res.min_cost), ""});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ────────────────────────────────────────────────────────────
//  Default Multi-Stage graph (Indian delivery zones)
//  4 stages: North → Central → South/East → Destination
// ────────────────────────────────────────────────────────────
inline std::vector<MSNode> getDefaultMSNodes() {
    return {
        {0,  0, "Delhi (Source)"},
        {1,  1, "Jaipur"},
        {2,  1, "Lucknow"},
        {3,  1, "Chandigarh"},
        {4,  2, "Mumbai"},
        {5,  2, "Nagpur"},
        {6,  2, "Kolkata"},
        {7,  3, "Bangalore"},
        {8,  3, "Chennai"},
        {9,  3, "Hyderabad"},
        {10, 4, "Final Hub (South)"}
    };
}

inline std::vector<MSEdge> getDefaultMSEdges() {
    return {
        // Stage 0 → 1
        {0, 1, 280},  // Delhi → Jaipur
        {0, 2, 500},  // Delhi → Lucknow
        {0, 3, 260},  // Delhi → Chandigarh
        // Stage 1 → 2
        {1, 4, 1150}, // Jaipur → Mumbai
        {1, 5, 1100}, // Jaipur → Nagpur
        {2, 5,  800}, // Lucknow → Nagpur
        {2, 6,  950}, // Lucknow → Kolkata
        {3, 4, 1400}, // Chandigarh → Mumbai
        {3, 6, 1600}, // Chandigarh → Kolkata
        // Stage 2 → 3
        {4, 7,  840}, // Mumbai → Bangalore
        {4, 9,  650}, // Mumbai → Hyderabad (via Pune)
        {5, 7, 1050}, // Nagpur → Bangalore
        {5, 9,  500}, // Nagpur → Hyderabad
        {5, 8, 1120}, // Nagpur → Chennai
        {6, 8, 1659}, // Kolkata → Chennai
        {6, 9, 1500}, // Kolkata → Hyderabad
        // Stage 3 → 4
        {7,  10, 350}, // Bangalore → Final Hub
        {8,  10, 350}, // Chennai → Final Hub
        {9,  10, 570}, // Hyderabad → Final Hub
    };
}