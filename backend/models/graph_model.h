#pragma once
#include <string>
#include <vector>
using namespace std;

// ============================================================
//  Graph Model
//  Weighted directed/undirected graph for city road network.
//  Nodes = delivery locations, Edges = roads, Weight = distance/cost
// ============================================================

struct Node {
    int    id;
    string name;
    double lat;   // latitude  (for Leaflet map)
    double lng;   // longitude (for Leaflet map)

    Node() : id(0), lat(0), lng(0) {}
    Node(int id, std::string name, double lat, double lng)
        : id(id), name(name), lat(lat), lng(lng) {}
};

struct Edge {
    int    from;
    int    to;
    double weight;   // distance in km / fuel cost / travel time

    Edge() : from(0), to(0), weight(0) {}
    Edge(int from, int to, double weight)
        : from(from), to(to), weight(weight) {}
};

struct Graph {
    int num_nodes;
    vector<Node> nodes;
    vector<Edge> edges;
    // Adjacency list: adj[u] = list of (v, weight)
    vector<vector<pair<int, double> > > adj;

    Graph() : num_nodes(0) {}

    void init(int n) {
        num_nodes = n;
        adj.assign(n, vector<pair<int, double> >());
    }

    void add_edge(int u, int v, double w, bool undirected = true) {
        adj[u].push_back(make_pair(v, w));
        if (undirected) adj[v].push_back(make_pair(u, w));
    }
};
