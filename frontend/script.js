// script.js — uses QGIS exported image as basemap and overlays nodes/edges/path

// ------------------------------
// Configuration
// ------------------------------
const NODES_JSON = 'data/nodes.json';
const EDGES_JSON = 'data/edges.json';
const PATH_JSON  = 'data/path.json';

// Provide your exported image and geographic extent
// Example: extent = [south, west, north, east]
const IMAGE_URL = 'data/_map.png';
const IMAGE_EXTENT = [12.965870244, 77.555446264, 12.998046159, 77.600511929]; // <-- change to match your QGIS export

// ------------------------------
// State variables
// ------------------------------
let map = null;
let nodeMarkers = {};
let edgeLayers = [];
let pathLayer = null;
let nodes = {};
let edges = [];
let pathInfo = null;

// UI elements
const infoEl = document.getElementById('info');
const btnRefresh = document.getElementById('btn-refresh');
const btnCenter = document.getElementById('btn-center');

// ------------------------------
// Utility functions
// ------------------------------
function setStatus(s) {
    infoEl.textContent = 'Status: ' + s;
}

function computeCenter(nodesObj) {
    const vals = Object.values(nodesObj);
    if (vals.length === 0) return [12.97, 77.59];
    let lat = 0, lon = 0;
    vals.forEach(p => { lat += p.lat; lon += p.lon; });
    return [lat / vals.length, lon / vals.length];
}

function clearMap() {
    Object.values(nodeMarkers).forEach(m => map.removeLayer(m));
    nodeMarkers = {};
    edgeLayers.forEach(l => map.removeLayer(l));
    edgeLayers = [];
    if (pathLayer) { map.removeLayer(pathLayer); pathLayer = null; }
}

// ------------------------------
// Initialize Leaflet with static QGIS image
// ------------------------------
function initMapWithImage(extent, imageUrl) {
    // extent: [south, west, north, east]
    const bounds = [[extent[0], extent[1]], [extent[2], extent[3]]]; // [[south,west],[north,east]]

    // Create map with CRS EPSG4326 and zoom constraints
    map = L.map('map', {
        crs: L.CRS.EPSG4326,
        minZoom: 10,  // higher minZoom
        maxZoom: 20,  // allow close zooming
        zoomSnap: 0.25,
        zoomDelta: 0.5,
    });

    // Add image overlay
    L.imageOverlay(imageUrl, bounds).addTo(map);

    // ⚡ Fit map tightly to image bounds
    map.fitBounds(bounds, { padding: [20, 20] });

    // Optional: add scale bar + attribution
    L.control.scale({ position: 'bottomleft', metric: true, imperial: false }).addTo(map);
}


// ------------------------------
// Map drawing functions
// ------------------------------
function addNodeMarker(id, lat, lon) {
    const marker = L.circleMarker([lat, lon], {
        radius: 6,
        fillColor: '#2b8cbe',
        color: '#123',
        weight: 1,
        opacity: 1,
        fillOpacity: 0.9
    }).addTo(map);

    marker.bindTooltip(`ID: ${id}`, {permanent: false});
    marker.on('click', () => {
        L.popup()
            .setLatLng([lat, lon])
            .setContent(`<b>Node ${id}</b><br/>lat: ${lat}<br/>lon: ${lon}`)
            .openOn(map);
    });

    nodeMarkers[id] = marker;
}

function addEdge(u, v, nodesObj, weight = null) {
    if (!nodesObj[u] || !nodesObj[v]) return;
    const latlngs = [
        [nodesObj[u].lat, nodesObj[u].lon],
        [nodesObj[v].lat, nodesObj[v].lon]
    ];
    const poly = L.polyline(latlngs, {weight: 2, opacity: 0.6}).addTo(map);
    if (weight !== null) poly.bindTooltip(`w: ${weight}`, {permanent: false});
    edgeLayers.push(poly);
}

function drawPath(pathArray, nodesObj) {
    if (!pathArray || pathArray.length < 2) return;
    const latlngs = pathArray.map(id => [nodesObj[id].lat, nodesObj[id].lon]);
    pathLayer = L.polyline(latlngs, {weight: 5, color: '#f97316', opacity: 0.95}).addTo(map);
    pathArray.forEach(id => {
        if (nodeMarkers[id]) nodeMarkers[id].setStyle({fillColor: '#f97316', radius: 7});
    });
}

// ------------------------------
// Data loading and rendering
// ------------------------------
async function loadAndRender() {
    try {
        setStatus('Loading nodes...');
        const nodesResp = await fetch(NODES_JSON);
        if (!nodesResp.ok) throw new Error('nodes.json not found (run backend first?)');
        const nodesArr = await nodesResp.json();

        setStatus('Loading edges...');
        const edgesResp = await fetch(EDGES_JSON);
        if (!edgesResp.ok) throw new Error('edges.json not found');
        const edgesArr = await edgesResp.json();

        // Convert arrays to objects
        nodes = {};
        nodesArr.forEach(n => { nodes[n.id] = {lat: n.lat, lon: n.lon}; });
        edges = edgesArr.map(e => ({u: e.u, v: e.v, w: e.weight}));

        // Try to load optional path.json
        setStatus('Loading path (optional)...');
        pathInfo = null;
        try {
            const pathResp = await fetch(PATH_JSON);
            if (pathResp.ok) pathInfo = await pathResp.json();
        } catch (_) {}

        // Initialize basemap if needed
        if (!map) initMapWithImage(IMAGE_EXTENT, IMAGE_URL);

        // Clear previous overlays
        clearMap();

        // Draw everything
        edges.forEach(e => addEdge(e.u, e.v, nodes, e.w));
        Object.keys(nodes).forEach(k => {
            const id = parseInt(k);
            addNodeMarker(id, nodes[id].lat, nodes[id].lon);
        });

        if (pathInfo && pathInfo.found && Array.isArray(pathInfo.path)) {
            drawPath(pathInfo.path, nodes);
            setStatus(`${pathInfo.algorithm} path: ${pathInfo.path.join(' → ')}`);
        } else {
            setStatus('Loaded graph. No path.json or path not found.');
        }

    } catch (err) {
        setStatus('Error: ' + err.message);
        console.error(err);
    }
}

// ------------------------------
// UI Handlers
// ------------------------------
btnRefresh.addEventListener('click', () => {
    setStatus('Refreshing...');
    loadAndRender();
});

btnCenter.addEventListener('click', () => {
    if (!map) return;
    const center = computeCenter(nodes);
    map.setView(center, 14);
});

// ------------------------------
// On page load
// ------------------------------
window.addEventListener('load', () => {
    setStatus('ready — click Refresh to load JSON');
    loadAndRender();
});
