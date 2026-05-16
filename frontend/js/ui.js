// ============================================================
//  ui.js — DOM rendering, tab switching, step replay.
//  Phase 3: Graph render functions use backend response data.
// ============================================================

// ============================================================
//  TAB SWITCHING
// ============================================================
document.querySelectorAll('.tab-btn').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.tab-btn').forEach(b  => b.classList.remove('active'));
    document.querySelectorAll('.tab-panel').forEach(p => p.classList.remove('active'));

    btn.classList.add('active');
    const tabId = btn.dataset.tab;
    document.getElementById('tab-' + tabId).classList.add('active');

    // Init map when Module 2 tab opens
    if (tabId === 'm2') {
      setTimeout(() => initMap(), 80);
    }
  });
});

// ============================================================
//  ALGORITHM SELECTOR BUTTONS
// ============================================================
function selectAlgo(btn, module) {
  btn.closest('.btn-group').querySelectorAll('.algo-btn')
     .forEach(b => b.classList.remove('active'));
  btn.classList.add('active');
  state[module + '_algo'] = btn.dataset.algo;
}

// ============================================================
//  MODULE 1 — Package input helpers
// ============================================================
let pkgIdCounter = 1;

function addPackage() {
  const name     = document.getElementById('m1-name').value.trim();
  const weight   = parseFloat(document.getElementById('m1-weight').value);
  const value    = parseFloat(document.getElementById('m1-value').value);
  const deadline = parseInt(document.getElementById('m1-deadline').value);
  const priority = parseInt(document.getElementById('m1-priority').value);
  const dest     = document.getElementById('m1-dest').value.trim();

  if (!name || isNaN(weight) || isNaN(value) || isNaN(deadline)) {
    alert('Please fill in all package fields.'); return;
  }

  const pkg = {
    id: pkgIdCounter++, name, weight, value, deadline, priority,
    destination: dest || 'Unknown'
  };

  state.packages.push(pkg);
  renderPackageList();
  ['m1-name','m1-weight','m1-value','m1-deadline','m1-dest']
    .forEach(id => document.getElementById(id).value = '');
}

function removePackage(id) {
  state.packages = state.packages.filter(p => p.id !== id);
  renderPackageList();
}

function renderPackageList() {
  const el = document.getElementById('m1-package-list');
  if (state.packages.length === 0) {
    el.innerHTML = '<p style="color:var(--text-muted);font-size:12px;padding:8px 0;">No packages yet.</p>';
    return;
  }

  const priorityLabel = { 3: 'High', 2: 'Med', 1: 'Low' };
  const priorityClass = { 3: 'pkg-priority-high', 2: 'pkg-priority-medium', 1: 'pkg-priority-low' };

  el.innerHTML = state.packages.map(p => `
    <div class="pkg-item ${priorityClass[p.priority] || ''}">
      <div>
        <span class="pkg-name">${p.name}</span>
        <span class="pkg-meta"> — ${p.weight}kg | val:${p.value} | dl:${p.deadline}h | ${priorityLabel[p.priority]}</span>
      </div>
      <button class="pkg-remove" onclick="removePackage(${p.id})">&times;</button>
    </div>
  `).join('');
}

function loadSamplePackages() {
  state.packages = [
    { id:101, name:"Electronics-A", weight:5,  value:80,  deadline:4,  priority:3, destination:"Delhi"     },
    { id:102, name:"Medicine-B",    weight:2,  value:100, deadline:2,  priority:3, destination:"Mumbai"    },
    { id:103, name:"Clothing-C",    weight:8,  value:40,  deadline:12, priority:1, destination:"Chennai"   },
    { id:104, name:"Documents-D",   weight:1,  value:60,  deadline:3,  priority:2, destination:"Kolkata"   },
    { id:105, name:"Fragile-E",     weight:3,  value:90,  deadline:6,  priority:3, destination:"Pune"      },
    { id:106, name:"Furniture-F",   weight:20, value:30,  deadline:24, priority:1, destination:"Jaipur"    },
    { id:107, name:"Books-G",       weight:4,  value:25,  deadline:18, priority:1, destination:"Hyderabad" },
    { id:108, name:"Perishable-H",  weight:6,  value:110, deadline:1,  priority:3, destination:"Bangalore" },
  ];
  pkgIdCounter = 200;
  renderPackageList();
}

// ============================================================
//  MODULE 1 — Render sort result
// ============================================================
function renderSortResult(data) {
  const meta = document.getElementById('m1-meta');
  meta.classList.remove('hidden');
  meta.innerHTML = `
    <div class="stat"><span class="stat-label">Algorithm</span><span class="stat-value">${data.algorithm}</span></div>
    <div class="stat"><span class="stat-label">Packages</span><span class="stat-value">${data.total_packages}</span></div>
    <div class="stat"><span class="stat-label">Comparisons</span><span class="stat-value">${data.comparisons}</span></div>
    <div class="stat"><span class="stat-label">Swaps</span><span class="stat-value">${data.swaps}</span></div>
    <div class="stat"><span class="stat-label">Time</span><span class="stat-value">${data.timing_ms.toFixed(3)} ms</span></div>
  `;

  const priorityLabel = { 3:'High', 2:'Med', 1:'Low' };
  const tagClass      = { 3:'tag-red', 2:'tag-yellow', 1:'tag-green' };
  const resultEl      = document.getElementById('m1-result');
  resultEl.innerHTML  = (data.sorted_packages || []).map((p, i) => `
    <div class="result-item">
      <span class="rank">${i + 1}</span>
      <span class="item-name">${p.name}</span>
      <span class="item-tags">
        <span class="tag ${tagClass[p.priority] || ''}">${priorityLabel[p.priority] || '?'}</span>
        <span class="tag">${p.weight}kg</span>
        <span class="tag">dl: ${p.deadline}h</span>
        <span class="tag tag-blue">val: ${p.value}</span>
        <span class="tag" style="color:var(--text-muted)">${p.destination}</span>
      </span>
    </div>
  `).join('');

  replaySteps('m1-steps', data.steps || []);
}

// ============================================================
//  MODULE 2 — Render shortest path result
// ============================================================
function renderPathResult(data) {
  const el = document.getElementById('m2-result-text');
  el.classList.remove('hidden');

  el.innerHTML = `
    <div class="stat"><span class="stat-label">Algorithm</span><span class="stat-value">${data.algorithm}</span></div>
    <div class="stat"><span class="stat-label">Route</span><span class="stat-value">${data.source_name || '—'} → ${data.target_name || '—'}</span></div>
    <div class="stat"><span class="stat-label">Total Cost</span><span class="stat-value">${data.reachable ? data.total_cost + ' km' : '∞'}</span></div>
    <div class="stat"><span class="stat-label">Reachable</span>
      <span class="stat-value" style="color:${data.reachable ? 'var(--green)' : 'var(--red)'}">
        ${data.reachable ? 'Yes' : 'No'}
      </span>
    </div>
    <div class="stat"><span class="stat-label">Comparisons</span><span class="stat-value">${data.comparisons || 0}</span></div>
    <div class="stat"><span class="stat-label">Time</span><span class="stat-value">${(data.timing_ms || 0).toFixed(3)} ms</span></div>
  `;

  // Show path as city name breadcrumb
  if (data.path && data.path.length > 0) {
    const pathHtml = data.path.map((n, i) => {
      const isFirst = i === 0;
      const isLast  = i === data.path.length - 1;
      const color   = isFirst ? '#34d399' : isLast ? '#f87171' : '#f59e0b';
      return `<span style="color:${color};font-weight:600">${n.name}</span>`;
    }).join(' <span style="color:#4a5280">→</span> ');

    el.innerHTML += `
      <div style="margin-top:10px;padding:10px;background:var(--bg-card,#161926);
        border-radius:6px;border:1px solid #2a3050;font-size:12px;line-height:1.8">
        <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:4px">PATH</div>
        ${pathHtml}
      </div>`;
  }

  // Draw on map using path from response (has real lat/lng)
  if (data.path && data.path.length >= 2 && data.reachable) {
    drawPath(data.path);
  }

  replaySteps('m2-steps', data.steps || []);
}

// ============================================================
//  MODULE 2 — Render MST result
// ============================================================
function renderMSTResult(data) {
  const el = document.getElementById('m2-result-text');
  el.classList.remove('hidden');

  el.innerHTML = `
    <div class="stat"><span class="stat-label">Algorithm</span><span class="stat-value">Prim's MST</span></div>
    <div class="stat"><span class="stat-label">Total Network</span><span class="stat-value">${data.total_weight} km</span></div>
    <div class="stat"><span class="stat-label">MST Edges</span><span class="stat-value">${(data.mst_edges || []).length}</span></div>
    <div class="stat"><span class="stat-label">Time</span><span class="stat-value">${(data.timing_ms || 0).toFixed(3)} ms</span></div>
  `;

  // Edge list
  if (data.mst_edges && data.mst_edges.length > 0) {
    const edgeHtml = data.mst_edges.map(e => `
      <div class="result-item">
        <span class="rank" style="color:#a855f7">⬡</span>
        <span class="item-name">${e.from_name} ↔ ${e.to_name}</span>
        <span class="item-tags">
          <span class="tag">${e.weight} km</span>
          <span class="tag" style="color:var(--text-muted)">${e.from_state}</span>
        </span>
      </div>
    `).join('');
    el.innerHTML += `<div style="margin-top:10px">${edgeHtml}</div>`;

    // Draw on map — pass all_stations from response for lat/lng lookup
    drawMST(data.mst_edges, data.all_stations || []);
  }

  replaySteps('m2-steps', data.steps || []);
}

// ============================================================
//  MODULE 2 — Render BFS/DFS traversal result
// ============================================================
function renderTraversalResult(data) {
  const el = document.getElementById('m2-result-text');
  el.classList.remove('hidden');

  el.innerHTML = `
    <div class="stat"><span class="stat-label">Algorithm</span><span class="stat-value">${data.algorithm}</span></div>
    <div class="stat"><span class="stat-label">Started From</span><span class="stat-value">${data.source_name || '—'}</span></div>
    <div class="stat"><span class="stat-label">Connected</span>
      <span class="stat-value" style="color:${data.is_connected ? 'var(--green)' : 'var(--red)'}">
        ${data.is_connected ? 'Yes — all stations reachable' : 'No — isolated stations exist'}
      </span>
    </div>
    <div class="stat"><span class="stat-label">Visited</span><span class="stat-value">${(data.visit_order || []).length} stations</span></div>
    <div class="stat"><span class="stat-label">Time</span><span class="stat-value">${(data.timing_ms || 0).toFixed(3)} ms</span></div>
  `;

  // Visit order as numbered city list
  if (data.visit_order && data.visit_order.length > 0) {
    const visitHtml = data.visit_order.map((s, i) => `
      <div class="result-item">
        <span class="rank">${i + 1}</span>
        <span class="item-name">${s.name}</span>
        <span class="item-tags">
          <span class="tag" style="color:var(--text-muted)">${s.state}</span>
        </span>
      </div>
    `).join('');
    el.innerHTML += `<div style="margin-top:10px">${visitHtml}</div>`;

    // Animate on map
    drawTraversal(data.visit_order);
  }

  replaySteps('m2-steps', data.steps || []);
}

// ============================================================
//  MODULE 3 — Render greedy result
// ============================================================
// ============================================================
//  REPLACE only the renderGreedyResult function in your ui.js
//  Copy this entire function and replace the existing one
// ============================================================

function renderGreedyResult(data) {
  const meta = document.getElementById('m3-meta');
  meta.classList.remove('hidden');

  // ── Status badge ──────────────────────────────────────────
  const isPending = data.status === 'pending';
  if (isPending) {
    meta.innerHTML = `<div class="stat">
      <span class="stat-label">Status</span>
      <span class="stat-value" style="color:var(--text-muted)">${data.message}</span>
    </div>`;
    replaySteps('m3-steps', data.steps || []);
    return;
  }

  // ── Meta stats ────────────────────────────────────────────
  meta.innerHTML = `
    <div class="stat"><span class="stat-label">Algorithm</span>
      <span class="stat-value">${data.algorithm}</span></div>
    <div class="stat"><span class="stat-label">Selected</span>
      <span class="stat-value" style="color:var(--green)">${(data.selected||[]).length} packages</span></div>
    <div class="stat"><span class="stat-label">Rejected</span>
      <span class="stat-value" style="color:var(--red)">${(data.rejected||[]).length} packages</span></div>
    <div class="stat"><span class="stat-label">Total Weight</span>
      <span class="stat-value">${Number(data.total_weight).toFixed(2)} kg
        ${data.capacity > 0 ? ' / ' + data.capacity + ' kg' : ''}</span></div>
    <div class="stat"><span class="stat-label">Total Value</span>
      <span class="stat-value" style="color:var(--green)">${Number(data.total_value).toFixed(2)}</span></div>
    <div class="stat"><span class="stat-label">Time</span>
      <span class="stat-value">${(data.timing_ms||0).toFixed(3)} ms</span></div>
    ${data.partial_note ? `<div class="stat"><span class="stat-label">Note</span>
      <span class="stat-value" style="color:#f59e0b">${data.partial_note}</span></div>` : ''}
  `;

  const resultEl = document.getElementById('m3-result');
  let html = '';

  // ── Fractional Knapsack — show fraction % ─────────────────
  if (data.algorithm === 'Fractional Knapsack' && data.fractional_items) {
    html += `<div style="color:#8892a4;font-size:10px;letter-spacing:.05em;
      margin:10px 0 4px;padding:0 2px">FRACTIONAL LOAD PLAN</div>`;

    data.fractional_items.forEach(fi => {
      const pct     = Math.round(fi.fraction * 100);
      const color   = pct === 100 ? 'var(--green)' : pct === 0 ? 'var(--red)' : '#f59e0b';
      const label   = pct === 100 ? 'FULL' : pct === 0 ? 'SKIP' : `${pct}%`;
      const barW    = pct + '%';

      html += `
        <div class="result-item" style="flex-direction:column;align-items:flex-start;gap:4px">
          <div style="display:flex;justify-content:space-between;width:100%;align-items:center">
            <span class="item-name">${fi.name}</span>
            <span class="tag" style="color:${color};border-color:${color}">${label}</span>
          </div>
          <div style="width:100%;height:4px;background:#1a1d27;border-radius:2px">
            <div style="width:${barW};height:100%;background:${color};border-radius:2px;
              transition:width .4s ease"></div>
          </div>
          <div style="font-size:10px;color:#8892a4">
            ${fi.taken_weight.toFixed(2)}kg taken
            | value ${fi.taken_value.toFixed(1)}
            | ratio ${fi.full_weight > 0 ? (fi.full_value/fi.full_weight).toFixed(2) : '—'}
          </div>
        </div>`;
    });

  } else {
    // ── Activity Selection & Job Scheduling ──────────────────
    const selHtml = (data.selected || []).map(p => {
      const priColor = p.priority===3 ? 'var(--red)' : p.priority===2 ? '#f59e0b' : 'var(--green)';
      const priLabel = p.priority===3 ? 'High' : p.priority===2 ? 'Med' : 'Low';
      return `
        <div class="result-item">
          <span class="rank" style="color:var(--green)">&#10003;</span>
          <span class="item-name">${p.name}</span>
          <span class="item-tags">
            <span class="tag tag-green">SELECTED</span>
            <span class="tag">${p.weight}kg</span>
            <span class="tag tag-blue">val:${p.value}</span>
            <span class="tag">dl:${p.deadline}h</span>
            <span class="tag" style="color:${priColor}">${priLabel}</span>
            ${p.destination ? `<span class="tag" style="color:var(--text-muted)">${p.destination}</span>` : ''}
          </span>
        </div>`;
    }).join('');

    const rejHtml = (data.rejected || []).map(p => `
      <div class="result-item">
        <span class="rank" style="color:var(--red)">&#10007;</span>
        <span class="item-name">${p.name}</span>
        <span class="item-tags">
          <span class="tag tag-red">REJECTED</span>
          <span class="tag">${p.weight}kg</span>
          <span class="tag">dl:${p.deadline}h</span>
          ${p.destination ? `<span class="tag" style="color:var(--text-muted)">${p.destination}</span>` : ''}
        </span>
      </div>`).join('');

    if (selHtml) {
      html += `<div style="color:#8892a4;font-size:10px;letter-spacing:.05em;
        margin:10px 0 4px">SELECTED PACKAGES</div>${selHtml}`;
    }
    if (rejHtml) {
      html += `<div style="color:#8892a4;font-size:10px;letter-spacing:.05em;
        margin:12px 0 4px">REJECTED PACKAGES</div>${rejHtml}`;
    }
  }

  resultEl.innerHTML = html;
  replaySteps('m3-steps', data.steps || []);
}

// ============================================================
//  MODULE 4 — Render DP result
// ============================================================
function renderDPResult(data) {
  const meta    = document.getElementById('m4-meta');
  const tableEl = document.getElementById('m4-dp-table');
  meta.classList.remove('hidden');
 
  if (data.status === 'pending') {
    meta.innerHTML = `<div class="stat"><span class="stat-label">Status</span>
      <span class="stat-value" style="color:var(--text-muted)">${data.message}</span></div>`;
    replaySteps('m4-steps', data.steps || []);
    return;
  }
 
  // ══════════════════════════════════════════════════════════
  //  0/1 KNAPSACK
  // ══════════════════════════════════════════════════════════
  if (data.algorithm === '0/1 Knapsack DP') {
    const dpWins = data.dp_value > data.greedy_value;
 
    meta.innerHTML = `
      <div class="stat"><span class="stat-label">Algorithm</span>
        <span class="stat-value">0/1 Knapsack DP</span></div>
      <div class="stat"><span class="stat-label">Capacity</span>
        <span class="stat-value">${data.capacity} kg</span></div>
      <div class="stat"><span class="stat-label">DP Value</span>
        <span class="stat-value" style="color:var(--green)">${data.dp_value}</span></div>
      <div class="stat"><span class="stat-label">Greedy Value</span>
        <span class="stat-value" style="color:${dpWins?'var(--red)':'var(--green)'}">
          ${data.greedy_value}</span></div>
      <div class="stat"><span class="stat-label">Verdict</span>
        <span class="stat-value" style="color:#f59e0b">${data.verdict}</span></div>
      <div class="stat"><span class="stat-label">Time</span>
        <span class="stat-value">${(data.timing_ms||0).toFixed(3)} ms</span></div>
    `;
 
    // DP selected vs Greedy selected side by side
    const dpHtml = (data.dp_selected||[]).map(p=>`
      <div class="result-item">
        <span class="rank" style="color:var(--green)">DP</span>
        <span class="item-name">${p.name}</span>
        <span class="item-tags">
          <span class="tag tag-green">✓</span>
          <span class="tag">${p.weight}kg</span>
          <span class="tag tag-blue">val:${p.value}</span>
        </span>
      </div>`).join('');
 
    const grHtml = (data.greedy_selected||[]).map(p=>`
      <div class="result-item">
        <span class="rank" style="color:#f59e0b">GR</span>
        <span class="item-name">${p.name}</span>
        <span class="item-tags">
          <span class="tag tag-yellow">✓</span>
          <span class="tag">${p.weight}kg</span>
          <span class="tag tag-blue">val:${p.value}</span>
        </span>
      </div>`).join('');
 
    tableEl.innerHTML = `
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:12px">
        <div>
          <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:6px">
            DP SELECTED (val=${data.dp_value})</div>
          ${dpHtml || '<p style="color:var(--text-muted);font-size:12px">None</p>'}
        </div>
        <div>
          <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:6px">
            GREEDY SELECTED (val=${data.greedy_value})</div>
          ${grHtml || '<p style="color:var(--text-muted);font-size:12px">None</p>'}
        </div>
      </div>
      ${data.dp_table && data.dp_table.length > 0 ? buildDPTable(data.dp_table) : ''}
    `;
 
  // ══════════════════════════════════════════════════════════
  //  FLOYD-WARSHALL
  // ══════════════════════════════════════════════════════════
  } else if (data.algorithm === 'Floyd-Warshall') {
    meta.innerHTML = `
      <div class="stat"><span class="stat-label">Algorithm</span>
        <span class="stat-value">Floyd-Warshall</span></div>
      <div class="stat"><span class="stat-label">Cities</span>
        <span class="stat-value">${data.n}</span></div>
      <div class="stat"><span class="stat-label">Shortest Link</span>
        <span class="stat-value" style="color:var(--green)">
          ${data.best_src_name} → ${data.best_dst_name} (${data.best_dist} km)</span></div>
      <div class="stat"><span class="stat-label">Time</span>
        <span class="stat-value">${(data.timing_ms||0).toFixed(3)} ms</span></div>
    `;
 
    // Sample paths
    const pathsHtml = (data.sample_paths||[]).map(p=>`
      <div class="result-item" style="flex-direction:column;align-items:flex-start;gap:3px">
        <div style="display:flex;justify-content:space-between;width:100%">
          <span class="item-name">${p.from} → ${p.to}</span>
          <span class="tag tag-blue">${p.cost} km</span>
        </div>
        <div style="font-size:11px;color:#8892a4">${p.path}</div>
      </div>`).join('');
 
    // Distance matrix (scrollable, colour-coded)
    let matHtml = '';
    if (data.distance_matrix && data.node_names) {
      const names = data.node_names;
      const mat   = data.distance_matrix;
      const n     = names.length;
      const maxVal= Math.max(...mat.flat().filter(v=>v>=0));
 
      let thead = '<tr><th></th>' + names.map(nm=>`<th style="font-size:9px;max-width:60px;overflow:hidden">${nm.split(' ')[0]}</th>`).join('') + '</tr>';
      let tbody = mat.map((row, i) => {
        const cells = row.map((v, j) => {
          if (i===j) return `<td style="background:#1a1d27;color:#4a5280">0</td>`;
          if (v<0)   return `<td style="color:#2a3050">∞</td>`;
          const intensity = Math.round((1 - v/maxVal) * 180);
          const bg = `rgba(79,142,247,${(intensity/255).toFixed(2)})`;
          return `<td style="background:${bg};color:#fff;font-size:10px">${v}</td>`;
        }).join('');
        return `<tr><th style="font-size:9px">${names[i].split(' ')[0]}</th>${cells}</tr>`;
      }).join('');
 
      matHtml = `
        <div style="margin-top:12px;overflow-x:auto">
          <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:6px">
            ALL-PAIRS DISTANCE MATRIX (km)</div>
          <table class="dp-table" style="font-size:10px">
            <thead>${thead}</thead>
            <tbody>${tbody}</tbody>
          </table>
        </div>`;
    }
 
    tableEl.innerHTML = `
      <div style="margin-bottom:12px">
        <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:6px">
          SAMPLE OPTIMAL PATHS</div>
        ${pathsHtml}
      </div>
      ${matHtml}
    `;
 
  // ══════════════════════════════════════════════════════════
  //  MULTI-STAGE DP
  // ══════════════════════════════════════════════════════════
  } else if (data.algorithm === 'Multi-Stage DP') {
    meta.innerHTML = `
      <div class="stat"><span class="stat-label">Algorithm</span>
        <span class="stat-value">Multi-Stage DP</span></div>
      <div class="stat"><span class="stat-label">Stages</span>
        <span class="stat-value">${data.num_stages}</span></div>
      <div class="stat"><span class="stat-label">Min Cost</span>
        <span class="stat-value" style="color:var(--green)">${data.min_cost} km</span></div>
      <div class="stat"><span class="stat-label">Time</span>
        <span class="stat-value">${(data.timing_ms||0).toFixed(3)} ms</span></div>
    `;
 
    // Stage diagram
    const stageColors = ['#3a6fd8','#7c5cfc','#f59e0b','#34d399','#f87171'];
    const stageLabels = ['Source (North)','Zone 1 (Central-N)','Zone 2 (Central-S)','Zone 3 (South)','Destination'];
 
    // Group nodes by stage
    const byStage = {};
    (data.nodes||[]).forEach(nd => {
      if (!byStage[nd.stage]) byStage[nd.stage] = [];
      byStage[nd.stage].push(nd);
    });
 
    const pathIds = new Set((data.path||[]).map(p=>p.id));
 
    let stageHtml = '';
    for (let s = 0; s < data.num_stages; ++s) {
      const color = stageColors[s] || '#8892a4';
      const nodes = byStage[s] || [];
      stageHtml += `
        <div style="text-align:center">
          <div style="color:${color};font-size:10px;font-weight:700;
            letter-spacing:.05em;margin-bottom:6px">
            STAGE ${s} — ${stageLabels[s]||''}
          </div>
          ${nodes.map(nd => {
            const onPath = pathIds.has(nd.id);
            return `<div style="
              padding:5px 10px;margin:3px 0;border-radius:6px;font-size:12px;
              border:1px solid ${onPath?color:'#2a3050'};
              background:${onPath?color+'22':'transparent'};
              color:${onPath?'#fff':'#8892a4'};
              font-weight:${onPath?'700':'400'}">
              ${onPath?'★ ':''}${nd.name}
            </div>`;
          }).join('')}
        </div>`;
    }
 
    // Optimal path breadcrumb
    const pathBreadcrumb = (data.path||[]).map((p,i)=>{
      const color = stageColors[p.stage]||'#8892a4';
      return `<span style="color:${color};font-weight:600">${p.name}</span>` +
             (i < data.path.length-1 ? ' <span style="color:#4a5280">→</span> ' : '');
    }).join('');
 
    tableEl.innerHTML = `
      <div style="padding:10px;background:var(--bg-card,#161926);border-radius:6px;
        border:1px solid #2a3050;margin-bottom:12px;font-size:12px;line-height:2">
        <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:4px">
          OPTIMAL DELIVERY ROUTE</div>
        ${pathBreadcrumb}
        <span style="color:#34d399;font-weight:700;margin-left:8px">= ${data.min_cost} km</span>
      </div>
      <div style="display:grid;grid-template-columns:repeat(${data.num_stages},1fr);
        gap:8px;padding:12px;background:#0d0f1a;border-radius:6px;
        border:1px solid #1a1d27">
        ${stageHtml}
      </div>
    `;
  }
 
  replaySteps('m4-steps', data.steps || []);
}
 
// Keep existing buildDPTable function — no change needed

function buildDPTable(dpTable) {
  if (!dpTable || dpTable.length === 0) return '';
  const numCols = dpTable[0].length;
  const headers = Array.from({length: numCols}, (_, i) => `<th>w=${i}</th>`).join('');
  const rows    = dpTable.map((row, i) =>
    `<tr><th>i=${i}</th>${row.map(v =>
      `<td class="${v > 0 ? 'dp-highlight' : ''}">${v}</td>`
    ).join('')}</tr>`
  ).join('');
  return `<table class="dp-table">
    <thead><tr><th></th>${headers}</tr></thead>
    <tbody>${rows}</tbody>
  </table>`;
}

// ============================================================
//  MODULE 5 — D&C and benchmark
// ============================================================
// ============================================================
//  REPLACE renderScaleResult AND renderBenchmark in ui.js
// ============================================================

function renderScaleResult(data) {
  const meta = document.getElementById('m5-meta');
  meta.classList.remove('hidden');

  if (data.status === 'pending') {
    meta.innerHTML = `<div class="stat"><span class="stat-label">Status</span>
      <span class="stat-value" style="color:var(--text-muted)">${data.message}</span></div>`;
    replaySteps('m5-steps', data.steps || []);
    return;
  }

  // ══════════════════════════════════════════════════════════
  //  D&C MERGE SORT
  // ══════════════════════════════════════════════════════════
  if (data.algorithm === 'D&C Merge Sort') {
    meta.innerHTML = `
      <div class="stat"><span class="stat-label">Algorithm</span>
        <span class="stat-value">D&C Merge Sort</span></div>
      <div class="stat"><span class="stat-label">Packages</span>
        <span class="stat-value">${data.total_packages}</span></div>
      <div class="stat"><span class="stat-label">Comparisons</span>
        <span class="stat-value">${data.comparisons}</span></div>
      <div class="stat"><span class="stat-label">Recursion Depth</span>
        <span class="stat-value">${data.depth}</span></div>
      <div class="stat"><span class="stat-label">Recurrence</span>
        <span class="stat-value" style="color:#f59e0b">${data.recurrence}</span></div>
      <div class="stat"><span class="stat-label">Complexity</span>
        <span class="stat-value" style="color:var(--green)">${data.complexity}</span></div>
      <div class="stat"><span class="stat-label">Time</span>
        <span class="stat-value">${(data.timing_ms||0).toFixed(3)} ms</span></div>
    `;

    // Sorted result list
    const priorityLabel = { 3:'High', 2:'Med', 1:'Low' };
    const tagClass      = { 3:'tag-red', 2:'tag-yellow', 1:'tag-green' };
    const listHtml = (data.sorted_packages||[]).map((p,i) => `
      <div class="result-item">
        <span class="rank">${i+1}</span>
        <span class="item-name">${p.name}</span>
        <span class="item-tags">
          <span class="tag ${tagClass[p.priority]||''}">${priorityLabel[p.priority]||'?'}</span>
          <span class="tag">${p.weight}kg</span>
          <span class="tag">dl:${p.deadline}h</span>
          <span class="tag tag-blue">val:${p.value}</span>
        </span>
      </div>`).join('');

    document.getElementById('m5-benchmark').classList.add('hidden');
    meta.innerHTML += listHtml ? `
      <div style="margin-top:12px">
        <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:6px">
          SORTED PACKAGES</div>
        ${listHtml}
      </div>` : '';

  // ══════════════════════════════════════════════════════════
  //  CLOSEST PAIR
  // ══════════════════════════════════════════════════════════
  } else if (data.algorithm === 'Closest Pair (D&C)') {
    meta.innerHTML = `
      <div class="stat"><span class="stat-label">Algorithm</span>
        <span class="stat-value">Closest Pair (D&C)</span></div>
      <div class="stat"><span class="stat-label">Closest Stations</span>
        <span class="stat-value" style="color:var(--green)">
          ${data.point1?.name} &amp; ${data.point2?.name}
        </span></div>
      <div class="stat"><span class="stat-label">Distance</span>
        <span class="stat-value" style="color:var(--green)">${data.distance_km} km</span></div>
      <div class="stat"><span class="stat-label">States</span>
        <span class="stat-value">${data.point1?.state} / ${data.point2?.state}</span></div>
      <div class="stat"><span class="stat-label">Recurrence</span>
        <span class="stat-value" style="color:#f59e0b">${data.recurrence}</span></div>
      <div class="stat"><span class="stat-label">Complexity</span>
        <span class="stat-value" style="color:var(--green)">${data.complexity}</span></div>
      <div class="stat"><span class="stat-label">Time</span>
        <span class="stat-value">${(data.timing_ms||0).toFixed(3)} ms</span></div>
    `;

    // Highlight the two closest stations on the map if map is visible
    if (data.point1 && data.point2 && typeof map !== 'undefined' && map) {
      clearLayers('path');
      const p1 = data.point1, p2 = data.point2;
      const line = L.polyline([[p1.lat,p1.lng],[p2.lat,p2.lng]],
        {color:'#34d399',weight:5,opacity:1,dashArray:'8,4'}).addTo(map);
      const m1 = L.circleMarker([p1.lat,p1.lng],{radius:12,fillColor:'#34d399',color:'#fff',weight:2,fillOpacity:1})
        .bindTooltip(`<strong>📍 ${p1.name}</strong><br>Closest pair`).addTo(map);
      const m2 = L.circleMarker([p2.lat,p2.lng],{radius:12,fillColor:'#34d399',color:'#fff',weight:2,fillOpacity:1})
        .bindTooltip(`<strong>📍 ${p2.name}</strong><br>Closest pair`).addTo(map);
      mapLayers.path.push(line,m1,m2);
      map.fitBounds([[p1.lat,p1.lng],[p2.lat,p2.lng]],{padding:[80,80]});
    }

  // ══════════════════════════════════════════════════════════
  //  ZONE DIVISION
  // ══════════════════════════════════════════════════════════
  } else if (data.algorithm === 'Zone Division (D&C)') {
    meta.innerHTML = `
      <div class="stat"><span class="stat-label">Algorithm</span>
        <span class="stat-value">Zone Division (D&C)</span></div>
      <div class="stat"><span class="stat-label">Zones Created</span>
        <span class="stat-value" style="color:var(--green)">${data.num_zones}</span></div>
      <div class="stat"><span class="stat-label">Recurrence</span>
        <span class="stat-value" style="color:#f59e0b">${data.recurrence}</span></div>
      <div class="stat"><span class="stat-label">Complexity</span>
        <span class="stat-value" style="color:var(--green)">${data.complexity}</span></div>
      <div class="stat"><span class="stat-label">Time</span>
        <span class="stat-value">${(data.timing_ms||0).toFixed(3)} ms</span></div>
    `;

    // Zone cards
    const zoneHtml = (data.zones||[]).map(z => {
      const stList = z.stations.map(s=>s.name).join(', ');
      return `
        <div style="padding:10px;border-radius:6px;border:1px solid ${z.color}33;
          background:${z.color}11;margin-bottom:8px">
          <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:4px">
            <span style="color:${z.color};font-weight:700;font-size:12px">
              Zone ${z.id+1}: ${z.name}</span>
            <span class="tag" style="border-color:${z.color};color:${z.color}">
              ${z.station_count} stations</span>
          </div>
          <div style="font-size:11px;color:#8892a4">${stList}</div>
        </div>`;
    }).join('');

    meta.innerHTML += `<div style="margin-top:12px">${zoneHtml}</div>`;

    // Draw zones on map
    if (typeof map !== 'undefined' && map && data.zones) {
      clearLayers('traversal');
      data.zones.forEach(z => {
        z.stations.forEach(s => {
          const dot = L.circleMarker([s.lat,s.lng],{
            radius:9, fillColor:z.color, color:'#fff',
            weight:2, fillOpacity:0.9, zIndexOffset:500
          }).bindTooltip(`<strong>${s.name}</strong><br>Zone ${z.id+1}: ${z.name}`,
            {direction:'top',className:'map-tooltip'}).addTo(map);
          mapLayers.traversal.push(dot);
        });
      });
    }
  }

  replaySteps('m5-steps', data.steps || []);
}

// ══════════════════════════════════════════════════════════
//  BENCHMARK — now with bar chart visualization
// ══════════════════════════════════════════════════════════
function renderBenchmark(data) {
  const el = document.getElementById('m5-benchmark');
  el.classList.remove('hidden');

  const algos  = ['merge_sort','quick_sort','heap_sort','dc_merge'];
  const labels = { merge_sort:'Merge Sort', quick_sort:'Quick Sort',
                   heap_sort:'Heap Sort',   dc_merge:'D&C Merge' };
  const colors = { merge_sort:'#4f8ef7', quick_sort:'#f59e0b',
                   heap_sort:'#34d399',  dc_merge:'#a855f7' };

  // Table
  const rows = algos.map(a => {
    if (!data[a]) return '';
    return `<tr>
      <td style="color:${colors[a]};font-weight:600">${labels[a]}</td>
      <td>${data[a].n100.toFixed(3)} ms</td>
      <td>${data[a].n1000.toFixed(3)} ms</td>
      <td>${data[a].n10000.toFixed(3)} ms</td>
    </tr>`;
  }).join('');

  // Bar chart for n=10000 (most visible differences)
  const maxTime = Math.max(...algos.map(a => data[a]?.n10000||0)) || 1;
  const bars = algos.map(a => {
    if (!data[a]) return '';
    const pct = ((data[a].n10000 / maxTime) * 100).toFixed(1);
    return `
      <div style="margin-bottom:8px">
        <div style="display:flex;justify-content:space-between;
          font-size:11px;margin-bottom:3px">
          <span style="color:${colors[a]}">${labels[a]}</span>
          <span style="color:#8892a4">${data[a].n10000.toFixed(3)} ms</span>
        </div>
        <div style="height:8px;background:#1a1d27;border-radius:4px;overflow:hidden">
          <div style="width:${pct}%;height:100%;background:${colors[a]};
            border-radius:4px;transition:width .6s ease"></div>
        </div>
      </div>`;
  }).join('');

  el.innerHTML = `
    <div style="margin-bottom:16px">
      <div style="color:#8892a4;font-size:10px;letter-spacing:.05em;margin-bottom:8px">
        PERFORMANCE AT n=10,000 PACKAGES</div>
      ${bars}
    </div>
    <table>
      <thead>
        <tr>
          <th>Algorithm</th>
          <th>n = 100</th>
          <th>n = 1,000</th>
          <th>n = 10,000</th>
        </tr>
      </thead>
      <tbody>${rows}</tbody>
    </table>
    <div style="margin-top:10px;font-size:11px;color:#8892a4;text-align:center">
      Master Theorem: T(n) = 2T(n/2) + O(n) → <span style="color:#34d399">O(n log n)</span>
    </div>
  `;

  const stepsEl = document.getElementById('m5-steps');
  if (stepsEl) stepsEl.innerHTML = `<div class="step-entry">
    <span class="step-num">✓</span>
    <span class="step-action">${data.message}</span>
  </div>`;
}
// ============================================================
//  STEP REPLAY — smooth animated step list
// ============================================================
function replaySteps(panelId, steps) {
  const el = document.getElementById(panelId);
  if (!el) return;
  el.innerHTML = '';

  if (!steps || steps.length === 0) {
    el.innerHTML = '<div class="step-entry"><span class="step-num">-</span><span class="step-action dummy">No steps returned.</span></div>';
    return;
  }

  steps.forEach((s, i) => {
    setTimeout(() => {
      const isPending = (s.action || '').startsWith('[PENDING]');
      const entry     = document.createElement('div');
      entry.className = 'step-entry';
      entry.innerHTML = `
        <span class="step-num">${s.step}</span>
        <span class="step-action ${isPending ? 'dummy' : ''}">${s.action}</span>
        ${s.dist >= 0 && s.node >= 0 ? `<span class="step-dist">${Math.round(s.dist)} km</span>` : ''}
      `;
      el.appendChild(entry);
      el.scrollTop = el.scrollHeight;
    }, i * 100);
  });
}

// Init
renderPackageList();