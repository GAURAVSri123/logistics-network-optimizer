#pragma once
#include <string>
#include <vector>
using namespace std;

// ============================================================
//  Vehicle Model
//  Represents a delivery vehicle with capacity constraints.
// ============================================================

struct Vehicle {
    int    id;
    string name;
    double capacity;       // max weight in kg
    double remaining;      // remaining capacity
    vector<int> assigned_packages;  // package IDs assigned

    Vehicle() : id(0), capacity(0), remaining(0) {}

    Vehicle(int id, string name, double capacity)
        : id(id), name(name), capacity(capacity), remaining(capacity) {}
};
