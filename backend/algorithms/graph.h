#pragma once
// ============================================================
//  Module 2 — Graph Algorithms
//  Dijkstra | Bellman-Ford | Prim's MST | BFS | DFS
//
//  Graph is weighted & undirected (bidirectional roads).
//  Edge weight = approximate road distance in km between
//  real Indian delivery stations / cities.
// ============================================================

#include <vector>
#include <string>
#include <queue>
#include <limits>
#include <algorithm>
#include <chrono>
#include <sstream>

// ────────────────────────────────────────────────────────────
//  Node — a delivery station (real Indian city)
// ────────────────────────────────────────────────────────────
struct Station {
    int         id;
    std::string name;       // city name
    std::string state;      // state name
    double      lat;        // latitude
    double      lng;        // longitude
};

// ────────────────────────────────────────────────────────────
//  Edge — road connection between two stations
// ────────────────────────────────────────────────────────────
struct Edge {
    int    from;
    int    to;
    double weight;   // km
};

// ────────────────────────────────────────────────────────────
//  Step trace
// ────────────────────────────────────────────────────────────
struct GraphStep {
    int         step;
    std::string action;
    int         node   = -1;   // node being processed (-1 = none)
    double      dist   = -1;   // current best distance
};

// ────────────────────────────────────────────────────────────
//  DEFAULT Indian Delivery Network
//  20 major cities + realistic road distances (km)
// ────────────────────────────────────────────────────────────

inline std::vector<Station> getIndianStations() {
    return {
        { 0, "Delhi",      "Delhi",         28.6139,  77.2090},
        { 1, "Gurgaon",    "Haryana",       28.4595,  77.0266},
        { 2, "Noida",      "Uttar Pradesh", 28.5355,  77.3910},
        { 3, "Agra",       "Uttar Pradesh", 27.1767,  78.0081},
        { 4, "Lucknow",    "Uttar Pradesh", 26.8467,  80.9462},
        { 5, "Kanpur",     "Uttar Pradesh", 26.4499,  80.3319},
        { 6, "Varanasi",   "Uttar Pradesh", 25.3176,  82.9739},
        { 7, "Jaipur",     "Rajasthan",     26.9124,  75.7873},
        { 8, "Jodhpur",    "Rajasthan",     26.2389,  73.0243},
        { 9, "Mumbai",     "Maharashtra",   19.0760,  72.8777},
        {10, "Pune",       "Maharashtra",   18.5204,  73.8567},
        {11, "Nagpur",     "Maharashtra",   21.1458,  79.0882},
        {12, "Hyderabad",  "Telangana",     17.3850,  78.4867},
        {13, "Bangalore",  "Karnataka",     12.9716,  77.5946},
        {14, "Chennai",    "Tamil Nadu",    13.0827,  80.2707},
        {15, "Kolkata",    "West Bengal",   22.5726,  88.3639},
        {16, "Bhubaneswar","Odisha",        20.2961,  85.8245},
        {17, "Patna",      "Bihar",         25.5941,  85.1376},
        {18, "Chandigarh", "Punjab",        30.7333,  76.7794},
        {19, "Ahmedabad",  "Gujarat",       23.0225,  72.5714}
    };
}

inline std::vector<Edge> getIndianEdges() {
    // Approximate road distances (km) — realistic, not straight-line
    return {
        // Delhi hub connections
        {0,  1,  30},    // Delhi ↔ Gurgaon
        {0,  2,  25},    // Delhi ↔ Noida
        {0,  3, 230},    // Delhi ↔ Agra
        {0,  7, 280},    // Delhi ↔ Jaipur
        {0, 18, 260},    // Delhi ↔ Chandigarh
        // UP corridor
        {2,  3, 210},    // Noida ↔ Agra
        {3,  5, 290},    // Agra ↔ Kanpur
        {4,  5,  80},    // Lucknow ↔ Kanpur
        {4,  6, 320},    // Lucknow ↔ Varanasi
        {5,  6, 400},    // Kanpur ↔ Varanasi
        {4, 17, 260},    // Lucknow ↔ Patna
        {6, 17, 300},    // Varanasi ↔ Patna
        // Rajasthan
        {7,  8, 340},    // Jaipur ↔ Jodhpur
        {7, 19, 660},    // Jaipur ↔ Ahmedabad
        {8, 19, 460},    // Jodhpur ↔ Ahmedabad
        // West corridor
        {1,  7, 270},    // Gurgaon ↔ Jaipur
        {19, 9, 530},    // Ahmedabad ↔ Mumbai
        {9, 10, 150},    // Mumbai ↔ Pune
        {9, 11, 830},    // Mumbai ↔ Nagpur
        {10, 11, 700},   // Pune ↔ Nagpur
        // South corridor
        {11, 12, 500},   // Nagpur ↔ Hyderabad
        {12, 13, 570},   // Hyderabad ↔ Bangalore
        {12, 14, 630},   // Hyderabad ↔ Chennai
        {13, 14, 350},   // Bangalore ↔ Chennai
        {10, 13, 840},   // Pune ↔ Bangalore
        // East corridor
        {17, 15, 580},   // Patna ↔ Kolkata
        {15, 16, 440},   // Kolkata ↔ Bhubaneswar
        {16, 14, 1050},  // Bhubaneswar ↔ Chennai
        {15, 6,  680},   // Kolkata ↔ Varanasi
        // North-South link
        {11, 6,  570},   // Nagpur ↔ Varanasi
        {18, 0,  260},   // Chandigarh ↔ Delhi (duplicate for clarity)
    };
}

// ────────────────────────────────────────────────────────────
//  Graph result structs
// ────────────────────────────────────────────────────────────
struct PathResult {
    std::string            algorithm;
    bool                   reachable   = false;
    double                 total_cost  = 0;
    std::vector<int>       path_ids;
    std::vector<GraphStep> steps;
    int                    comparisons = 0;
    double                 timing_ms   = 0.0;
    bool                   has_negative_cycle = false;
};

struct MSTResult {
    std::string            algorithm;
    double                 total_weight = 0;
    std::vector<Edge>      mst_edges;
    std::vector<GraphStep> steps;
    double                 timing_ms   = 0.0;
};

struct TraversalResult {
    std::string            algorithm;
    std::vector<int>       visit_order;
    bool                   is_connected = false;
    std::vector<GraphStep> steps;
    double                 timing_ms   = 0.0;
};

// ============================================================
//  Adjacency list builder
// ============================================================
static std::vector<std::vector<std::pair<int,double>>>
buildAdj(int n, const std::vector<Edge>& edges) {
    std::vector<std::vector<std::pair<int,double>>> adj(n);
    for (const auto& e : edges) {
        if (e.from >= 0 && e.from < n && e.to >= 0 && e.to < n) {
            adj[e.from].push_back({e.to,   e.weight});
            adj[e.to  ].push_back({e.from, e.weight});
        }
    }
    return adj;
}

// ============================================================
//  1. DIJKSTRA
// ============================================================
inline PathResult runDijkstra(
    const std::vector<Station>& nodes,
    const std::vector<Edge>&    edges,
    int src, int dst)
{
    PathResult res;
    res.algorithm = "Dijkstra";
    int n = (int)nodes.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist(n, INF);
    std::vector<int>    prev(n, -1);
    std::vector<bool>   visited(n, false);

    auto adj = buildAdj(n, edges);

    dist[src] = 0;
    // min-heap: {dist, node}
    std::priority_queue<std::pair<double,int>,
                        std::vector<std::pair<double,int>>,
                        std::greater<std::pair<double,int>>> pq;
    pq.push({0, src});

    res.steps.push_back({stepNo++,
        "Dijkstra started from " + nodes[src].name +
        " → " + nodes[dst].name, src, 0});

    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (visited[u]) continue;
        visited[u] = true;
        ++res.comparisons;

        res.steps.push_back({stepNo++,
            "Visit " + nodes[u].name +
            " (dist=" + std::to_string((int)d) + " km)", u, d});

        if (u == dst) {
            res.steps.push_back({stepNo++,
                "Reached destination: " + nodes[dst].name +
                " — total " + std::to_string((int)d) + " km", dst, d});
            break;
        }

        for (auto [v, w] : adj[u]) {
            ++res.comparisons;
            if (!visited[v] && dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                prev[v] = u;
                pq.push({dist[v], v});
                res.steps.push_back({stepNo++,
                    "Relax edge " + nodes[u].name + " → " + nodes[v].name +
                    " = " + std::to_string((int)dist[v]) + " km", v, dist[v]});
            }
        }
    }

    // Reconstruct path
    if (dist[dst] < INF) {
        res.reachable  = true;
        res.total_cost = dist[dst];
        std::vector<int> path;
        for (int cur = dst; cur != -1; cur = prev[cur])
            path.push_back(cur);
        std::reverse(path.begin(), path.end());
        res.path_ids = path;

        std::string pathStr;
        for (size_t i = 0; i < path.size(); ++i) {
            if (i) pathStr += " → ";
            pathStr += nodes[path[i]].name;
        }
        res.steps.push_back({stepNo++,
            "Shortest path: " + pathStr +
            " (" + std::to_string((int)res.total_cost) + " km)", dst, res.total_cost});
    } else {
        res.reachable = false;
        res.steps.push_back({stepNo++,
            "No path found from " + nodes[src].name +
            " to " + nodes[dst].name, -1, -1});
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  2. BELLMAN-FORD
// ============================================================
inline PathResult runBellmanFord(
    const std::vector<Station>& nodes,
    const std::vector<Edge>&    edges,
    int src, int dst)
{
    PathResult res;
    res.algorithm = "Bellman-Ford";
    int n = (int)nodes.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist(n, INF);
    std::vector<int>    prev(n, -1);
    dist[src] = 0;

    // Build directed edge list (both directions for undirected)
    std::vector<Edge> dirEdges;
    for (const auto& e : edges) {
        dirEdges.push_back(e);
        dirEdges.push_back({e.to, e.from, e.weight});
    }

    res.steps.push_back({stepNo++,
        "Bellman-Ford started: " + nodes[src].name +
        " → " + nodes[dst].name +
        " | " + std::to_string(n-1) + " relaxation rounds", src, 0});

    // Relax n-1 times
    for (int i = 1; i <= n-1; ++i) {
        bool updated = false;
        for (const auto& e : dirEdges) {
            if (dist[e.from] < INF &&
                dist[e.from] + e.weight < dist[e.to]) {
                dist[e.to] = dist[e.from] + e.weight;
                prev[e.to] = e.from;
                updated = true;
                ++res.comparisons;
            }
        }
        res.steps.push_back({stepNo++,
            "Round " + std::to_string(i) + ": " +
            (updated ? "distances updated" : "no update (converged early)"),
            -1, -1});
        if (!updated) break; // early exit
    }

    // Check negative cycles
    res.has_negative_cycle = false;
    for (const auto& e : dirEdges) {
        if (dist[e.from] < INF &&
            dist[e.from] + e.weight < dist[e.to]) {
            res.has_negative_cycle = true;
            res.steps.push_back({stepNo++,
                "WARNING: Negative cycle detected!", -1, -1});
            break;
        }
    }

    if (dist[dst] < INF) {
        res.reachable  = true;
        res.total_cost = dist[dst];
        std::vector<int> path;
        for (int cur = dst; cur != -1; cur = prev[cur])
            path.push_back(cur);
        std::reverse(path.begin(), path.end());
        res.path_ids = path;

        std::string pathStr;
        for (size_t i = 0; i < path.size(); ++i) {
            if (i) pathStr += " → ";
            pathStr += nodes[path[i]].name;
        }
        res.steps.push_back({stepNo++,
            "Shortest path: " + pathStr +
            " (" + std::to_string((int)res.total_cost) + " km)", dst, res.total_cost});
    } else {
        res.reachable = false;
        res.steps.push_back({stepNo++,
            "No path from " + nodes[src].name + " to " + nodes[dst].name, -1, -1});
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  3. PRIM'S MST
// ============================================================
inline MSTResult runPrimMST(
    const std::vector<Station>& nodes,
    const std::vector<Edge>&    edges)
{
    MSTResult res;
    res.algorithm = "Prim's MST";
    int n = (int)nodes.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> key(n, INF);
    std::vector<int>    parent(n, -1);
    std::vector<bool>   inMST(n, false);

    auto adj = buildAdj(n, edges);

    key[0] = 0;
    std::priority_queue<std::pair<double,int>,
                        std::vector<std::pair<double,int>>,
                        std::greater<>> pq;
    pq.push({0, 0});

    res.steps.push_back({stepNo++,
        "Prim's MST: building minimum delivery network across " +
        std::to_string(n) + " stations", 0, 0});

    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (inMST[u]) continue;
        inMST[u] = true;

        if (parent[u] != -1) {
            Edge e{parent[u], u, d};
            res.mst_edges.push_back(e);
            res.total_weight += d;
            res.steps.push_back({stepNo++,
                "Add edge: " + nodes[parent[u]].name +
                " ↔ " + nodes[u].name +
                " (" + std::to_string((int)d) + " km) | MST total: " +
                std::to_string((int)res.total_weight) + " km", u, d});
        } else {
            res.steps.push_back({stepNo++,
                "Start MST from " + nodes[u].name, u, 0});
        }

        for (auto [v, w] : adj[u]) {
            if (!inMST[v] && w < key[v]) {
                key[v]    = w;
                parent[v] = u;
                pq.push({w, v});
                res.steps.push_back({stepNo++,
                    "Update key: " + nodes[v].name +
                    " via " + nodes[u].name +
                    " = " + std::to_string((int)w) + " km", v, w});
            }
        }
    }

    res.steps.push_back({stepNo++,
        "MST complete: " + std::to_string((int)res.mst_edges.size()) +
        " edges, total " + std::to_string((int)res.total_weight) + " km", -1, -1});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  4. BFS
// ============================================================
inline TraversalResult runBFS(
    const std::vector<Station>& nodes,
    const std::vector<Edge>&    edges,
    int src)
{
    TraversalResult res;
    res.algorithm = "BFS";
    int n = (int)nodes.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    auto adj = buildAdj(n, edges);
    std::vector<bool> visited(n, false);
    std::queue<int> q;

    visited[src] = true;
    q.push(src);

    res.steps.push_back({stepNo++,
        "BFS delivery scan from " + nodes[src].name, src, 0});

    while (!q.empty()) {
        int u = q.front(); q.pop();
        res.visit_order.push_back(u);
        res.steps.push_back({stepNo++,
            "Visit station: " + nodes[u].name +
            " (" + nodes[u].state + ")", u, (double)res.visit_order.size()});

        for (auto [v, w] : adj[u]) {
            if (!visited[v]) {
                visited[v] = true;
                q.push(v);
                res.steps.push_back({stepNo++,
                    "Queue: " + nodes[v].name +
                    " via " + nodes[u].name +
                    " (" + std::to_string((int)w) + " km)", v, w});
            }
        }
    }

    // Check connectivity
    res.is_connected = ((int)res.visit_order.size() == n);
    res.steps.push_back({stepNo++,
        std::string("Network is ") +
        (res.is_connected ? "fully connected" : "NOT fully connected") +
        " — " + std::to_string(res.visit_order.size()) +
        "/" + std::to_string(n) + " stations reachable", -1, -1});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}

// ============================================================
//  5. DFS
// ============================================================
namespace dfs_detail {
inline void dfs(int u,
    const std::vector<Station>& nodes,
    const std::vector<std::vector<std::pair<int,double>>>& adj,
    std::vector<bool>& visited,
    std::vector<int>& order,
    std::vector<GraphStep>& steps, int& stepNo)
{
    visited[u] = true;
    order.push_back(u);
    steps.push_back({stepNo++,
        "DFS visit: " + nodes[u].name +
        " (" + nodes[u].state + ")", u, (double)order.size()});

    for (auto [v, w] : adj[u]) {
        if (!visited[v]) {
            steps.push_back({stepNo++,
                "Explore edge: " + nodes[u].name +
                " → " + nodes[v].name +
                " (" + std::to_string((int)w) + " km)", v, w});
            dfs(v, nodes, adj, visited, order, steps, stepNo);
        }
    }
}
} // namespace dfs_detail

inline TraversalResult runDFS(
    const std::vector<Station>& nodes,
    const std::vector<Edge>&    edges,
    int src)
{
    TraversalResult res;
    res.algorithm = "DFS";
    int n = (int)nodes.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    int stepNo = 1;

    auto adj = buildAdj(n, edges);
    std::vector<bool> visited(n, false);

    res.steps.push_back({stepNo++,
        "DFS delivery scan from " + nodes[src].name, src, 0});

    dfs_detail::dfs(src, nodes, adj, visited, res.visit_order, res.steps, stepNo);

    res.is_connected = ((int)res.visit_order.size() == n);
    res.steps.push_back({stepNo++,
        std::string("DFS complete — ") +
        std::to_string(res.visit_order.size()) + "/" +
        std::to_string(n) + " stations visited. Network " +
        (res.is_connected ? "is" : "is NOT") + " fully connected", -1, -1});

    auto t1 = std::chrono::high_resolution_clock::now();
    res.timing_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
    return res;
}