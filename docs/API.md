# API Reference — Logistics Network Optimizer

Base URL: `http://localhost:8080`

All `POST` endpoints accept and return `application/json`.

---

## GET `/api/health`

Health check — confirm the server is running.

**Response**
```json
{
  "status": "ok",
  "server": "Logistics Optimizer",
  "phase": 6
}
```

---

## POST `/api/prioritize`

**Module 1 — Sorting**

Sort a list of packages using a chosen algorithm.

**Request Body**
```json
{
  "algorithm": "merge",
  "sort_key": "priority",
  "packages": [
    {
      "id": 1,
      "name": "Electronics-A",
      "weight": 5,
      "value": 80,
      "deadline": 4,
      "priority": 3,
      "destination": "Delhi"
    }
  ]
}
```

| Field | Type | Values | Description |
|-------|------|--------|-------------|
| `algorithm` | string | `merge`, `quick`, `heap`, `bubble` | Sorting algorithm to use |
| `sort_key` | string | `priority`, `weight`, `value`, `deadline` | Field to sort by |
| `packages` | array | — | List of package objects |

**Response**
```json
{
  "algorithm": "Merge Sort",
  "sort_key": "priority",
  "sorted": [ /* package objects in sorted order */ ],
  "steps": [
    { "step": 1, "action": "SPLIT", "left": [...], "right": [...] },
    { "step": 2, "action": "MERGE", "left": [...], "right": [...] }
  ],
  "timing_ms": 0.12
}
```

---

## POST `/api/shortest-path`

**Module 2 — Graph**

Find the shortest path between two delivery stations.

**Request Body**
```json
{
  "algorithm": "dijkstra",
  "source": 0,
  "target": 4,
  "nodes": [
    { "id": 0, "name": "Delhi", "state": "Delhi", "lat": 28.6139, "lng": 77.2090 }
  ],
  "edges": [
    { "from": 0, "to": 1, "weight": 1400 }
  ]
}
```

| Field | `algorithm` value | Description |
|-------|------------------|-------------|
| Dijkstra | `dijkstra` | Non-negative weights, O((V+E) log V) |
| Bellman-Ford | `bellman_ford` | Handles negative weights, O(VE) |

**Response**
```json
{
  "algorithm": "Dijkstra",
  "source": 0,
  "target": 4,
  "path": [0, 7, 8, 1, 4],
  "path_names": ["Delhi", "Jaipur", "Ahmedabad", "Mumbai", "Bangalore"],
  "distance": 2400.0,
  "steps": [ /* GraphStep objects */ ],
  "timing_ms": 0.08
}
```

---

## POST `/api/mst`

**Module 2 — Graph**

Compute the Minimum Spanning Tree using Prim's algorithm.

**Request Body**
```json
{
  "nodes": [ /* station objects */ ],
  "edges": [ /* edge objects */ ]
}
```

**Response**
```json
{
  "algorithm": "Prim's MST",
  "total_weight": 5430.0,
  "mst_edges": [
    { "from": 0, "to": 7, "weight": 280 }
  ],
  "steps": [ /* GraphStep objects */ ],
  "timing_ms": 0.05
}
```

---

## POST `/api/traversal`

**Module 2 — Graph**

Run BFS or DFS traversal from a source node.

**Request Body**
```json
{
  "algorithm": "bfs",
  "source": 0,
  "nodes": [ /* station objects */ ],
  "edges": [ /* edge objects */ ]
}
```

| `algorithm` | Description |
|------------|-------------|
| `bfs` | Breadth-First Search |
| `dfs` | Depth-First Search |

**Response**
```json
{
  "algorithm": "BFS",
  "source": 0,
  "visit_order": [0, 1, 2, 7, 8, 3, 4, 6, 5, 9],
  "visit_names": ["Delhi", "Gurgaon", "Noida", ...],
  "steps": [ /* GraphStep objects */ ]
}
```

---

## POST `/api/assign-vehicle`

**Module 3 — Greedy**

Assign packages to a vehicle using a greedy strategy.

**Request Body**
```json
{
  "strategy": "activity",
  "capacity": 30,
  "packages": [ /* package objects */ ]
}
```

| `strategy` | Algorithm | Optimizes for |
|-----------|-----------|--------------|
| `activity` | Activity Selection | Max non-overlapping deliveries |
| `fractional` | Fractional Knapsack | Max value/weight ratio |
| `job` | Job Scheduling (EDF) | Max value before deadlines |

**Response**
```json
{
  "algorithm": "Activity Selection",
  "strategy": "activity",
  "selected": [ /* package objects */ ],
  "rejected": [ /* package objects */ ],
  "total_value": 340.0,
  "total_weight": 17.0,
  "capacity": 30.0,
  "steps": [ /* GreedyStep objects */ ],
  "timing_ms": 0.03
}
```

---

## POST `/api/optimal-cost`

**Module 4 — Dynamic Programming**

Find the optimal package selection or all-pairs shortest paths.

**Request Body**
```json
{
  "algorithm": "knapsack",
  "capacity": 30,
  "packages": [ /* package objects */ ],
  "nodes": [ /* optional: for floyd_warshall */ ],
  "edges": [ /* optional: for floyd_warshall */ ]
}
```

| `algorithm` | Description |
|------------|-------------|
| `knapsack` | 0/1 Knapsack — optimal integer package selection |
| `floyd_warshall` | Floyd-Warshall — all-pairs shortest paths |

**Response (knapsack)**
```json
{
  "algorithm": "0/1 Knapsack DP",
  "dp_value": 380,
  "greedy_value": 360.0,
  "dp_selected": [ /* package objects */ ],
  "dp_table": [ /* 2D int array */ ],
  "steps": [ /* DPStep objects */ ],
  "verdict": "DP optimal",
  "timing_ms": 0.21
}
```

---

## POST `/api/scale`

**Module 5 — Divide & Conquer**

Run D&C algorithms on packages or station coordinates.

**Request Body**
```json
{
  "algorithm": "closest_pair",
  "packages": [ /* package objects */ ],
  "nodes": [ /* station objects */ ]
}
```

| `algorithm` | Description |
|------------|-------------|
| `dc_sort` | D&C Merge Sort with recurrence trace |
| `closest_pair` | Closest pair of delivery stations |
| `zone_division` | Divide stations into delivery zones |

---

## GET `/api/benchmark`

**Module 5 — Benchmarking**

Compare timing across all sorting algorithms on a fixed dataset.

**Response**
```json
{
  "results": [
    { "algorithm": "Merge Sort", "n": 1000, "timing_ms": 1.2 },
    { "algorithm": "Quick Sort", "n": 1000, "timing_ms": 0.9 },
    { "algorithm": "Heap Sort",  "n": 1000, "timing_ms": 1.1 },
    { "algorithm": "Bubble Sort","n": 1000, "timing_ms": 48.3 }
  ]
}
```

---

## Common Data Schemas

### Package Object
```json
{
  "id": 1,
  "name": "Electronics-A",
  "weight": 5.0,
  "value": 80.0,
  "deadline": 4,
  "priority": 3,
  "priority_label": "High",
  "destination": "Delhi"
}
```

### Station (Node) Object
```json
{
  "id": 0,
  "name": "Delhi",
  "state": "Delhi",
  "lat": 28.6139,
  "lng": 77.2090
}
```

### Edge Object
```json
{
  "from": 0,
  "to": 1,
  "weight": 1400
}
```
