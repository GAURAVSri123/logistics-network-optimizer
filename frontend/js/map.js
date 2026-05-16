// ============================================================
//  map.js — Leaflet map for Module 2.
//  Phase 3: Loads real Indian stations from /api/stations.
//  Shows city names, road edges, shortest path, MST, traversal.
// ============================================================

let map       = null;
let mapLayers = { nodes: [], edges: [], path: [], mst: [], traversal: [] };

// Cached station data from backend
let stationData = null;  // { stations: [...], edges: [...] }

// ============================================================
//  Init map — called when Module 2 tab opens
// ============================================================
async function initMap() {
  if (map) {
    // Already initialized — just refresh size in case tab was hidden
    setTimeout(() => map.invalidateSize(), 100);
    return;
  }

  map = L.map('map', {
    center:      [22.5, 80.0],   // center of India
    zoom:        5,
    zoomControl: true
  });

  // Dark tile matching UI theme
  L.tileLayer('https://{s}.basemaps.cartocdn.com/dark_all/{z}/{x}/{y}{r}.png', {
    attribution: '&copy; <a href="https://www.openstreetmap.org/">OpenStreetMap</a>, &copy; <a href="https://carto.com/">CartoDB</a>',
    maxZoom: 18
  }).addTo(map);

  // Load stations from backend then draw
  await loadAndDrawNetwork();

  // Populate the source/target dropdowns with real city names
  populateStationSelects();
}

// ============================================================
//  Load station data from backend and draw full network
// ============================================================
async function loadAndDrawNetwork() {
  try {
    const res  = await fetch(`${API}/stations`);
    stationData = await res.json();
    state.stationsCache = stationData;
    drawNetwork();
  } catch (err) {
    console.error('Could not load stations:', err);
  }
}

// ============================================================
//  Draw all stations (nodes) + roads (edges)
// ============================================================
function drawNetwork() {
  if (!map || !stationData) return;
  clearLayers('nodes');
  clearLayers('edges');

  const { stations, edges } = stationData;

  // Draw edges first (below nodes)
  edges.forEach(edge => {
    const from = stations[edge.from];
    const to   = stations[edge.to];
    if (!from || !to) return;

    const line = L.polyline(
      [[from.lat, from.lng], [to.lat, to.lng]],
      { color: '#2a3050', weight: 1.5, opacity: 0.8 }
    ).addTo(map);

    // Distance label at midpoint
    const midLat = (from.lat + to.lat) / 2;
    const midLng = (from.lng + to.lng) / 2;
    const label  = L.marker([midLat, midLng], {
      icon: L.divIcon({
        html: `<span style="
          background:rgba(20,23,35,0.9);color:#5a6480;
          padding:1px 4px;border-radius:3px;
          font-size:9px;border:1px solid #2a3050;
          white-space:nowrap;">${edge.weight} km</span>`,
        className: '',
        iconAnchor: [18, 7]
      })
    }).addTo(map);

    mapLayers.edges.push(line, label);
  });

  // Draw station markers with city names
  stations.forEach(s => {
    // Outer circle marker
    const marker = L.circleMarker([s.lat, s.lng], {
      radius:      7,
      fillColor:   '#3a6fd8',
      color:       '#6a9ff7',
      weight:      1.5,
      fillOpacity: 0.9
    }).addTo(map);

    // City name label always visible
    const nameLabel = L.marker([s.lat, s.lng], {
      icon: L.divIcon({
        html: `<div style="
          color:#c8d4f0;font-size:10px;font-weight:600;
          white-space:nowrap;margin-top:-22px;margin-left:10px;
          text-shadow:0 1px 3px #000,0 0 6px #000;">
          ${s.name}
        </div>`,
        className: '',
        iconAnchor: [0, 0]
      })
    }).addTo(map);

    // Tooltip with full info on hover
    marker.bindTooltip(`
      <strong>${s.name}</strong><br>
      State: ${s.state}<br>
      ID: ${s.id}<br>
      <small>${s.lat.toFixed(4)}, ${s.lng.toFixed(4)}</small>
    `, { direction: 'top', className: 'map-tooltip' });

    mapLayers.nodes.push(marker, nameLabel);
  });
}

// ============================================================
//  Populate source/target <select> dropdowns with city names
// ============================================================
function populateStationSelects() {
  if (!stationData) return;

  // Replace the plain number inputs with city name selects
  const srcInput = document.getElementById('m2-source');
  const dstInput = document.getElementById('m2-target');
  if (!srcInput || !dstInput) return;

  // Only replace once (check if already a select)
  if (srcInput.tagName === 'SELECT') return;

  const makeSelect = (defaultVal) => {
    const sel = document.createElement('select');
    sel.style.cssText = srcInput.style.cssText;
    sel.className = srcInput.className || '';
    sel.style.width = '100%';
    sel.style.background = 'var(--bg-input, #1a1d27)';
    sel.style.color = 'var(--text-primary, #e2e8f0)';
    sel.style.border = '1px solid var(--border, #2e3347)';
    sel.style.borderRadius = '6px';
    sel.style.padding = '8px 10px';
    sel.style.fontSize = '13px';

    stationData.stations.forEach(s => {
      const opt = document.createElement('option');
      opt.value = s.id;
      opt.textContent = `${s.id} — ${s.name} (${s.state})`;
      if (s.id === defaultVal) opt.selected = true;
      sel.appendChild(opt);
    });
    return sel;
  };

  // Replace source input
  const srcSel = makeSelect(0);
  srcSel.id = 'm2-source';
  srcInput.parentNode.replaceChild(srcSel, srcInput);

  // Replace target input
  const dstSel = makeSelect(14);   // default: Bangalore
  dstSel.id = 'm2-target';
  dstInput.parentNode.replaceChild(dstSel, dstInput);
}

// ============================================================
//  Draw shortest path result
// ============================================================
function drawPath(pathNodes) {
  if (!map || !pathNodes || pathNodes.length < 2) return;
  clearLayers('path');

  const coords = pathNodes.map(n => [n.lat, n.lng]);

  // Glow effect — two lines (thick dim + thin bright)
  const glow = L.polyline(coords, {
    color: '#1a56f5', weight: 10, opacity: 0.25
  }).addTo(map);

  const line = L.polyline(coords, {
    color: '#4f8ef7', weight: 4, opacity: 1
  }).addTo(map);

  mapLayers.path.push(glow, line);

  // Waypoint markers
  pathNodes.forEach((n, i) => {
    const isFirst = i === 0;
    const isLast  = i === pathNodes.length - 1;
    const color   = isFirst ? '#34d399' : isLast ? '#f87171' : '#f59e0b';
    const radius  = (isFirst || isLast) ? 11 : 7;

    const dot = L.circleMarker([n.lat, n.lng], {
      radius, fillColor: color, color: '#fff',
      weight: 2, fillOpacity: 1, zIndexOffset: 1000
    }).bindTooltip(
      `<strong>${isFirst ? '🟢 SOURCE' : isLast ? '🔴 DEST' : '🟡 VIA'}: ${n.name}</strong><br>${n.state}`,
      { direction: 'top', className: 'map-tooltip' }
    ).addTo(map);

    mapLayers.path.push(dot);
  });

  map.fitBounds(line.getBounds(), { padding: [50, 50] });
}

// ============================================================
//  Draw MST edges
//  data.mst_edges contains {from, to, weight, from_name, to_name}
//  data.all_stations has the full station list with lat/lng
// ============================================================
function drawMST(mstEdges, allStations) {
  if (!map || !mstEdges || !allStations) return;
  clearLayers('mst');

  // Build id → station lookup
  const byId = {};
  allStations.forEach(s => { byId[s.id] = s; });

  mstEdges.forEach(edge => {
    const from = byId[edge.from];
    const to   = byId[edge.to];
    if (!from || !to) return;

    const line = L.polyline(
      [[from.lat, from.lng], [to.lat, to.lng]],
      { color: '#a855f7', weight: 4, opacity: 0.9, dashArray: '8,4' }
    ).bindTooltip(
      `MST: ${edge.from_name} ↔ ${edge.to_name}<br>${edge.weight} km`,
      { className: 'map-tooltip' }
    ).addTo(map);

    mapLayers.mst.push(line);
  });
}

// ============================================================
//  Animate BFS/DFS visit order on map
// ============================================================
function drawTraversal(visitOrder) {
  if (!map || !visitOrder || visitOrder.length === 0) return;
  clearLayers('traversal');

  visitOrder.forEach((station, i) => {
    setTimeout(() => {
      // Color transitions from cyan → yellow as we visit more nodes
      const t     = i / visitOrder.length;
      const color = t < 0.5 ? '#22d3ee' : '#f59e0b';

      const dot = L.circleMarker([station.lat, station.lng], {
        radius: 9, fillColor: color, color: '#fff',
        weight: 2, fillOpacity: 0.85, zIndexOffset: 500
      }).bindTooltip(
        `<strong>#${i+1}: ${station.name}</strong><br>${station.state}`,
        { direction: 'top', className: 'map-tooltip' }
      ).addTo(map);

      mapLayers.traversal.push(dot);
    }, i * 200);   // 200ms between each visited node animation
  });
}

// ============================================================
//  Helpers
// ============================================================
function clearLayers(type) {
  if (!map) return;
  mapLayers[type].forEach(l => map.removeLayer(l));
  mapLayers[type] = [];
}