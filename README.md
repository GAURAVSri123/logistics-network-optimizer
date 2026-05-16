# 🚚 Logistics Network Optimizer

> A full-stack C++ + JavaScript application that applies core **Design and Analysis of Algorithms** concepts to solve real-world logistics problems — shortest delivery routes, optimal package selection, vehicle assignment, and more — visualized on an interactive map of India.

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus)
![JavaScript](https://img.shields.io/badge/JavaScript-ES6-yellow?logo=javascript)
![License](https://img.shields.io/badge/License-MIT-green)
![Status](https://img.shields.io/badge/Status-Complete-brightgreen)

---

## 📋 Table of Contents

- [Overview](#-overview)
- [Algorithms Implemented](#-algorithms-implemented)
- [Project Structure](#-project-structure)
- [Getting Started](#-getting-started)
  - [Prerequisites](#prerequisites)
  - [Build & Run (Linux/macOS)](#build--run-linuxmacos)
  - [Build & Run (Windows)](#build--run-windows)
- [API Reference](#-api-reference)
- [Frontend Modules](#-frontend-modules)
- [Test Data](#-test-data)
- [Contributing](#-contributing)
- [License](#-license)

---

## 🔍 Overview

This project was built as a **DAA (Design and Analysis of Algorithms)** course project. It demonstrates how classical algorithms — sorting, graph traversal, greedy methods, dynamic programming, and divide & conquer — can be applied to solve practical logistics and delivery optimization problems.

The backend is a lightweight C++ HTTP server. The frontend is a vanilla JS dashboard with an interactive Leaflet map showing real Indian cities as delivery stations.

**Key Features:**
- 📦 Package prioritization using multiple sorting algorithms
- 🗺️ Shortest path finding (Dijkstra, Bellman-Ford) on a real Indian city graph
- 🌲 Minimum Spanning Tree (Prim's) for network cost optimization
- 🚛 Greedy vehicle assignment strategies
- 🧮 0/1 Knapsack DP for optimal load selection
- ⚡ Divide & Conquer benchmarking with step-by-step visualizations
- 📊 Live algorithm step replay in the browser

---

## 🧠 Algorithms Implemented

| Module | Algorithm | Paradigm | Complexity |
|--------|-----------|----------|------------|
| M1 — Sorting | Merge Sort, Quick Sort, Heap Sort, Bubble Sort | Comparison Sort | O(n log n) |
| M2 — Graph | Dijkstra's Shortest Path | Greedy / BFS | O((V+E) log V) |
| M2 — Graph | Bellman-Ford | DP / Relaxation | O(VE) |
| M2 — Graph | Prim's MST | Greedy | O(E log V) |
| M2 — Graph | BFS & DFS Traversal | Graph Search | O(V+E) |
| M3 — Greedy | Activity Selection | Greedy | O(n log n) |
| M3 — Greedy | Fractional Knapsack | Greedy | O(n log n) |
| M3 — Greedy | Job Scheduling (EDF) | Greedy | O(n log n) |
| M4 — DP | 0/1 Knapsack | Dynamic Programming | O(nW) |
| M4 — DP | Floyd-Warshall | Dynamic Programming | O(V³) |
| M4 — DP | Multi-Stage DP | Dynamic Programming | O(V²) |
| M5 — D&C | Merge Sort (D&C) | Divide & Conquer | O(n log n) |
| M5 — D&C | Closest Pair of Points | Divide & Conquer | O(n log n) |
| M5 — D&C | Zone Division | Divide & Conquer | O(n log n) |

---

## 📁 Project Structure

```
logistics-network-optimizer/
│
├── backend/
│   ├── main.cpp                  ← HTTP server entry point (all API routes)
│   ├── algorithms/
│   │   ├── sorting.h             ← M1: Merge, Quick, Heap, Bubble Sort
│   │   ├── graph.h               ← M2: Dijkstra, Bellman-Ford, Prim's, BFS, DFS
│   │   ├── greedy.h              ← M3: Activity Selection, Fractional Knapsack
│   │   ├── dp.h                  ← M4: 0/1 Knapsack, Floyd-Warshall, Multi-Stage
│   │   └── divide_conquer.h      ← M5: D&C Merge Sort, Closest Pair, Zone Division
│   ├── models/
│   │   ├── package.h             ← Package data struct
│   │   ├── vehicle.h             ← Vehicle data struct
│   │   └── graph_model.h         ← Graph / Station / Edge structs
│   ├── utils/
│   │   └── timer.h               ← High-resolution benchmarking utility
│   └── libs/
│       ├── json.hpp              ← nlohmann/json (bundled)
│       └── miniserver.h          ← Lightweight HTTP server (no Boost required)
│
├── frontend/
│   ├── index.html                ← Single-page dashboard
│   ├── css/
│   │   └── style.css             ← Dashboard styling
│   └── js/
│       ├── api.js                ← All fetch() calls to backend endpoints
│       ├── map.js                ← Leaflet map: stations, routes, MST edges
│       └── ui.js                 ← Tab switching, step replay, chart rendering
│
├── test_data/
│   └── sample_input.json         ← Sample packages + graph for quick testing
│
├── docs/
│   └── API.md                    ← Full API endpoint documentation
│
├── build.sh                      ← One-command build script (Linux/macOS)
├── .gitignore
├── LICENSE
└── README.md
```

---

## 🚀 Getting Started

### Prerequisites

| Dependency | Purpose | Notes |
|-----------|---------|-------|
| `g++` ≥ 9 | Compile C++17 backend | Part of GCC / MinGW |
| A modern browser | Run the frontend | Chrome, Firefox, Edge |

> ✅ **No external C++ libraries required.** `json.hpp` and `miniserver.h` are bundled in `backend/libs/`.

---

### Build & Run (Linux/macOS)

```bash
# 1. Clone the repository
git clone https://github.com/YOUR_USERNAME/logistics-network-optimizer.git
cd logistics-network-optimizer

# 2. Build the backend
chmod +x build.sh
./build.sh

# 3. Run the server
./backend/server

# 4. Open the frontend
# Open frontend/index.html in your browser
```

Expected server output:
```
==================================================
  Logistics Optimizer — Backend Server
  Listening at : http://localhost:8080
  Open browser : frontend/index.html
==================================================
```

---

### Build & Run (Windows)

```powershell
# Requires MinGW-w64 (https://www.mingw-w64.org/)

cd backend
g++ -std=c++17 -O2 -o server.exe main.cpp -lws2_32

# Run
.\server.exe
```

Then open `frontend/index.html` in your browser.

---

## 📡 API Reference

All endpoints are served at `http://localhost:8080`. See [`docs/API.md`](docs/API.md) for full request/response schemas.

| Method | Endpoint | Module | Description |
|--------|----------|--------|-------------|
| `GET` | `/api/health` | — | Server health check |
| `POST` | `/api/prioritize` | M1 | Sort packages by algorithm |
| `POST` | `/api/shortest-path` | M2 | Dijkstra / Bellman-Ford |
| `POST` | `/api/mst` | M2 | Prim's Minimum Spanning Tree |
| `POST` | `/api/traversal` | M2 | BFS / DFS from a source node |
| `POST` | `/api/assign-vehicle` | M3 | Greedy vehicle assignment |
| `POST` | `/api/optimal-cost` | M4 | 0/1 Knapsack & Floyd-Warshall |
| `POST` | `/api/scale` | M5 | Divide & Conquer algorithms |
| `GET` | `/api/benchmark` | M5 | Timing comparison across algorithms |

---

## 🖥️ Frontend Modules

| Tab | What it shows |
|-----|--------------|
| **Module 1 — Sorting** | Run sorting algorithms on packages; watch step-by-step swap/compare replay |
| **Module 2 — Graph** | Interactive Leaflet map with 20 Indian cities; find shortest path, MST, BFS/DFS |
| **Module 3 — Greedy** | Activity selection, fractional knapsack, job scheduling with decision trace |
| **Module 4 — DP** | 0/1 Knapsack DP table, Floyd-Warshall all-pairs matrix, Multi-stage path |
| **Module 5 — D&C** | D&C merge sort recurrence tree, closest pair, zone division, benchmark charts |

---

## 🧪 Test Data

[`test_data/sample_input.json`](test_data/sample_input.json) contains ready-to-use test inputs:

- **8 packages** with weight, value, priority, and deadline
- **10-node delivery graph** (real Indian cities: Delhi, Mumbai, Kolkata, Chennai…)
- **18 edges** with realistic road distances in km
- **Example API call bodies** for every endpoint

Load it in the dashboard by clicking **"Load Sample Data"** in any module.

---

## 🤝 Contributing

Contributions, bug reports, and feature requests are welcome!

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/new-algorithm`
3. Commit your changes: `git commit -m 'Add Floyd-Warshall visualization'`
4. Push to your branch: `git push origin feature/new-algorithm`
5. Open a Pull Request

Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) before submitting a PR.

---

## 📄 License

This project is licensed under the **MIT License** — see [`LICENSE`](LICENSE) for details.

---

## 👤 Author

Built as a DAA course project. Feel free to use it for learning, reference, or building upon.

> ⭐ If this project helped you understand algorithms, consider giving it a star!
