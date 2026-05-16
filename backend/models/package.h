#pragma once
#include <string>
using namespace std;

// ============================================================
//  Package Model
//  Represents a single delivery request in the system.
// ============================================================

struct Package {
    int    id;
    string name;
    double weight;       // kg
    double value;        // delivery value / revenue
    int    deadline;     // hours from now
    int    priority;     // 3=High, 2=Medium, 1=Low
    string destination;
        // default constructor (non parametrized) 
    Package() : id(0), weight(0), value(0), deadline(0), priority(1) {}
        // parametrized constructor
    Package(int id, string name, double weight, double value,
            int deadline, int priority, string destination)
        : id(id), name(name), weight(weight), value(value),
          deadline(deadline), priority(priority), destination(destination) {}
};
