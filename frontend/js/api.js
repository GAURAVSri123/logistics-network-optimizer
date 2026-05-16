// ============================================================
//  api.js — All fetch() calls to the C++ backend.
//  Phase 3: Uses real Indian station data from /api/stations
//  NO algorithm logic here. Only HTTP calls + response routing.
// ============================================================

const API = 'http://localhost:8080/api';

// ============================================================
//  Shared state
// ============================================================
const state = {
  packages:      [],          // Module 1 package list
  m1_algo:       'merge',
  m2_algo:       'dijkstra',
  m3_algo:       'activity',
  m4_algo:       'knapsack',
  m5_algo:       'sort',
  stationsCache: null,        // cached from /api/stations
};

// ============================================================
//  SERVER HEALTH CHECK
// ============================================================
async function checkHealth() {
  try {
    const res  = await fetch(`${API}/health`);
    const data = await res.json();
    if (data.status === 'ok') {
      document.getElementById('server-dot').className    = 'status-dot online';
      document.getElementById('server-label').textContent = 'Server connected';
    }
  } catch {
    document.getElementById('server-dot').className    = 'status-dot offline';
    document.getElementById('server-label').textContent = 'Server offline — start ./server';
  }
}
checkHealth();
setInterval(checkHealth, 5000);

// ============================================================
//  Load all Indian stations from backend (called once on M2 open)
// ============================================================
async function loadStations() {
  if (state.stationsCache) return state.stationsCache;
  try {
    const res  = await fetch(`${API}/stations`);
    const data = await res.json();
    state.stationsCache = data;
    return data;
  } catch (err) {
    console.error('Failed to load stations:', err);
    return null;
  }
}

// ============================================================
//  MODULE 1 — POST /api/prioritize
// ============================================================
async function runPrioritize() {
  if (state.packages.length === 0) {
    alert('Add at least one package first, or click "Load Sample Data".');
    return;
  }
  showLoading('m1-steps', 'Running ' + state.m1_algo + ' sort...');
  try {
    const res  = await fetch(`${API}/prioritize`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify({ algorithm: state.m1_algo, packages: state.packages })
    });
    const data = await res.json();
    renderSortResult(data);
  } catch (err) {
    showError('m1-steps', err.message);
  }
}

// ============================================================
//  MODULE 2 — POST /api/shortest-path
//  Sends NO nodes/edges — backend uses its own Indian network
// ============================================================
async function runShortestPath() {
  const src = parseInt(document.getElementById('m2-source').value);
  const dst = parseInt(document.getElementById('m2-target').value);

  if (isNaN(src) || isNaN(dst)) {
    alert('Please enter valid source and target node IDs (0–19).');
    return;
  }
  if (src < 0 || src > 19 || dst < 0 || dst > 19) {
    alert('Node IDs must be between 0 and 19.\nSee the station list on the map.');
    return;
  }

  showLoading('m2-steps', 'Running ' + state.m2_algo + '...');
  try {
    const res  = await fetch(`${API}/shortest-path`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify({ source: src, target: dst, algorithm: state.m2_algo })
    });
    const data = await res.json();
    renderPathResult(data);
  } catch (err) {
    showError('m2-steps', err.message);
  }
}

// ============================================================
//  MODULE 2b — POST /api/mst
// ============================================================
async function runMST() {
  showLoading('m2-steps', "Running Prim's MST...");
  try {
    const res  = await fetch(`${API}/mst`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify({})   // backend uses default Indian network
    });
    const data = await res.json();
    renderMSTResult(data);
  } catch (err) {
    showError('m2-steps', err.message);
  }
}

// ============================================================
//  MODULE 2c — POST /api/traversal
// ============================================================
async function runTraversal(algo) {
  const src = parseInt(document.getElementById('m2-source').value) || 0;
  showLoading('m2-steps', 'Running ' + algo.toUpperCase() + '...');
  try {
    const res  = await fetch(`${API}/traversal`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify({ source: src, algorithm: algo })
    });
    const data = await res.json();
    renderTraversalResult(data);
  } catch (err) {
    showError('m2-steps', err.message);
  }
}

// ============================================================
//  MODULE 3 — POST /api/assign-vehicle
// ============================================================
async function runAssignVehicle() {
  if (state.packages.length === 0) {
    alert('Add packages in Module 1 first.');
    return;
  }
  const capacity = parseFloat(document.getElementById('m3-capacity').value);
  showLoading('m3-steps', 'Running greedy assignment...');
  try {
    const res  = await fetch(`${API}/assign-vehicle`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify({ packages: state.packages, capacity, strategy: state.m3_algo })
    });
    const data = await res.json();
    renderGreedyResult(data);
  } catch (err) {
    showError('m3-steps', err.message);
  }
}

// ============================================================
//  MODULE 4 — POST /api/optimal-cost
// ============================================================
async function runOptimalCost() {
  const capacity = parseInt(document.getElementById('m4-capacity').value);
  const algo     = state.m4_algo;
  showLoading('m4-steps', 'Running ' + algo + '...');

  const body = { algorithm: algo, capacity };
  if (algo === 'knapsack') {
    if (state.packages.length === 0) { alert('Add packages in Module 1 first.'); return; }
    body.packages = state.packages;
  } else {
    body.source = 0; body.target = 14; body.stages = 3;
  }
  try {
    const res  = await fetch(`${API}/optimal-cost`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify(body)
    });
    const data = await res.json();
    renderDPResult(data);
  } catch (err) {
    showError('m4-steps', err.message);
  }
}

// ============================================================
//  MODULE 5 — POST /api/scale
// ============================================================
async function runScale() {
  const algo = state.m5_algo;
  showLoading('m5-steps', 'Running ' + algo + '...');
  const body = { algorithm: algo };
  if (algo === 'sort') {
    if (state.packages.length === 0) { alert('Add packages in Module 1 first.'); return; }
    body.packages = state.packages;
  } else {
    body.num_zones = 4;
  }
  try {
    const res  = await fetch(`${API}/scale`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify(body)
    });
    const data = await res.json();
    renderScaleResult(data);
  } catch (err) {
    showError('m5-steps', err.message);
  }
}

// ============================================================
//  BENCHMARK — GET /api/benchmark
// ============================================================
async function runBenchmark() {
  showLoading('m5-steps', 'Running benchmark on n=100, 1000, 10000...');
  document.getElementById('m5-benchmark').classList.add('hidden');
  try {
    const res  = await fetch(`${API}/benchmark`);
    const data = await res.json();
    renderBenchmark(data);
  } catch (err) {
    showError('m5-steps', err.message);
  }
}

// ============================================================
//  HELPERS
// ============================================================
function showLoading(stepsId, msg) {
  const el = document.getElementById(stepsId);
  if (el) el.innerHTML = `<div class="step-entry"><span class="step-num">...</span><span class="step-action">${msg}</span></div>`;
}

function showError(stepsId, msg) {
  const el = document.getElementById(stepsId);
  if (el) el.innerHTML = `<div class="step-entry"><span class="step-num" style="color:var(--red)">ERR</span><span class="step-action" style="color:var(--red)">${msg} — Is the server running on port 8080?</span></div>`;
}