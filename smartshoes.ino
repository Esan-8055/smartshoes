#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <Wire.h>

// ==========================================
// CONFIGURATION
// ==========================================
const char *ssid = "jega";
const char *password = "logjega@123";

#define PIN_SDA 21
#define PIN_SCL 22

#define FSR_HEEL 34
#define FSR_MID 35
#define FSR_TOE 32

// ==========================================
// GLOBALS
// ==========================================
WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);
Adafruit_MPU6050 mpu;

char jsonBuffer[384];

// Forward Declarations
void broadcastSensorData();
void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);

// ==========================================
// WEB APP (V3.0 HYPER-PRO)
// ==========================================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>HYBIX PRO | Medical Gait Analysis</title>
  
  <link rel="preconnect" href="https://fonts.googleapis.com">
  <link href="https://fonts.googleapis.com/css2?family=Exo+2:wght@300;400;500;700&display=swap" rel="stylesheet">
  
  <script type="importmap">
    { 
      "imports": { 
        "three": "https://unpkg.com/three@0.160.0/build/three.module.js", 
        "three/addons/": "https://unpkg.com/three@0.160.0/examples/jsm/" 
      } 
    }
  </script>

  <style>
    :root {
      --bg-core: #03070f;
      --bg-gradient: radial-gradient(circle at 50% 50%, #0c162b 0%, #03070f 100%);
      --glass: rgba(10, 20, 38, 0.7);
      --glass-border: 1px solid rgba(100, 200, 255, 0.15);
      --neon-cyan: #00f3ff;
      --neon-pink: #ff00c8;
      --neon-red: #ff0055;
      --neon-green: #00ff9d;
      --neon-amber: #ff9f00;
      --text-main: #e0faff;
      --text-dim: #7a9cb0;
    }
    
    * { 
      margin: 0; 
      padding: 0; 
      box-sizing: border-box; 
      scrollbar-width: thin;
      scrollbar-color: rgba(100, 200, 255, 0.2) transparent;
    }
    
    body { 
      font-family: 'Exo 2', sans-serif; 
      background: var(--bg-gradient); 
      color: var(--text-main); 
      height: 100vh; 
      overflow: hidden; 
      display: flex; 
      flex-direction: column; 
    }

    /* HEADER */
    header {
      height: 65px; 
      padding: 0 2rem; 
      display: flex; 
      align-items: center; 
      justify-content: space-between;
      background: rgba(3, 7, 15, 0.85); 
      border-bottom: var(--glass-border); 
      backdrop-filter: blur(10px);
      z-index: 100;
      box-shadow: 0 4px 30px rgba(0, 0, 0, 0.5);
    }
    
    .brand { 
      font-size: 1.6rem; 
      letter-spacing: 3px; 
      font-weight: 700; 
      color: var(--neon-cyan); 
      text-transform: uppercase; 
      text-shadow: 0 0 10px rgba(0, 243, 255, 0.3);
    }
    
    .brand span {
      color: #ffffff;
      font-weight: 300;
    }

    .badge-container {
      display: flex;
      gap: 10px;
      align-items: center;
    }
    
    .status-pill { 
      padding: 6px 16px; 
      border-radius: 20px; 
      font-weight: 500;
      font-size: 0.8rem; 
      letter-spacing: 1px;
      transition: all 0.3s ease;
    }
    
    .status-pill.connected { 
      border: 1px solid var(--neon-green); 
      color: var(--neon-green); 
      background: rgba(0, 255, 157, 0.08); 
      box-shadow: 0 0 10px rgba(0, 255, 157, 0.2);
    }

    .status-pill.offline { 
      border: 1px solid var(--neon-red); 
      color: var(--neon-red); 
      background: rgba(255, 0, 85, 0.08); 
      box-shadow: 0 0 10px rgba(255, 0, 85, 0.2);
    }
    
    .status-pill.sim { 
      border: 1px solid var(--neon-amber); 
      color: var(--neon-amber); 
      background: rgba(255, 159, 0, 0.08); 
      box-shadow: 0 0 10px rgba(255, 159, 0, 0.2);
      animation: pulse 2.0s infinite;
    }

    @keyframes pulse {
      0% { opacity: 0.6; }
      50% { opacity: 1.0; }
      100% { opacity: 0.6; }
    }

    main { 
      flex: 1; 
      display: flex; 
      position: relative; 
      overflow: hidden; 
    }

    /* 3D VIEWPORT */
    #stage { 
      flex: 1; 
      position: relative; 
    }
    
    .stage-overlay { 
      position: absolute; 
      top: 25px; 
      left: 25px; 
      pointer-events: none; 
      z-index: 5;
    }
    
    .big-stat { 
      font-size: 4.5rem; 
      font-weight: 700; 
      line-height: 1; 
      color: #ffffff;
      text-shadow: 0 0 25px rgba(0, 243, 255, 0.4); 
      transition: transform 0.2s cubic-bezier(0.175, 0.885, 0.32, 1.275), color 0.2s;
    }
    
    .stat-label { 
      font-size: 0.85rem; 
      color: var(--text-dim); 
      text-transform: uppercase; 
      letter-spacing: 2px; 
      margin-bottom: 4px;
    }

    .badge-activity {
      display: inline-block;
      margin-top: 8px;
      padding: 4px 10px;
      background: rgba(255, 255, 255, 0.05);
      border-radius: 4px;
      font-size: 1.1rem;
      font-weight: 700;
      color: var(--neon-cyan);
      border: 1px solid rgba(0, 243, 255, 0.2);
    }

    /* HORIZONTAL DIAGNOSTIC CARD RAIL */
    .health-rail {
      position: absolute; 
      bottom: 0; 
      left: 0; 
      right: 360px; 
      height: 190px;
      display: flex; 
      gap: 15px; 
      padding: 15px 25px 25px 25px;
      overflow-x: auto;
      background: linear-gradient(to top, var(--bg-core) 70%, transparent);
      z-index: 10;
    }
    
    .health-card {
      min-width: 270px;
      background: var(--glass);
      border: var(--glass-border);
      border-radius: 12px;
      padding: 16px;
      display: flex; 
      flex-direction: column; 
      justify-content: space-between;
      transition: all 0.4s cubic-bezier(0.16, 1, 0.3, 1);
      position: relative; 
      overflow: hidden;
      backdrop-filter: blur(15px);
    }
    
    .health-card::before { 
      content: ''; 
      position: absolute; 
      left: 0; 
      top: 0; 
      bottom: 0; 
      width: 4px; 
      background: var(--text-dim); 
      transition: all 0.3s ease; 
    }
    
    .hc-title { 
      font-size: 0.95rem; 
      font-weight: 700; 
      color: #ffffff; 
      margin-bottom: 6px; 
    }
    
    .hc-desc { 
      font-size: 0.78rem; 
      color: var(--text-dim); 
      line-height: 1.4; 
    }
    
    .hc-icon { 
      font-size: 1.6rem; 
      align-self: flex-end; 
      opacity: 0.4; 
      transition: all 0.3s;
    }

    .health-card.warning { 
      background: rgba(255, 0, 85, 0.08); 
      border-color: rgba(255, 0, 85, 0.4); 
      box-shadow: 0 8px 32px rgba(255, 0, 85, 0.15), inset 0 0 10px rgba(255, 0, 85, 0.05);
      transform: translateY(-3px);
    }
    
    .health-card.warning::before { 
      background: var(--neon-red); 
      box-shadow: 0 0 10px var(--neon-red);
    }
    
    .health-card.warning .hc-icon { 
      opacity: 1;
      transform: scale(1.1);
    }

    .health-card.good { 
      background: rgba(0, 255, 157, 0.05); 
      border-color: rgba(0, 255, 157, 0.3); 
      box-shadow: 0 8px 32px rgba(0, 255, 157, 0.08);
    }
    
    .health-card.good::before { 
      background: var(--neon-green); 
      box-shadow: 0 0 10px var(--neon-green);
    }
    
    .health-card.good .hc-icon { 
      opacity: 0.9; 
    }

    .health-card:hover {
      background: rgba(20, 35, 60, 0.85);
      border-color: rgba(0, 243, 255, 0.35);
      transform: translateY(-2px);
    }

    /* SIDEBAR PANEL */
    .sidebar {
      width: 360px;
      background: rgba(4, 8, 17, 0.93);
      border-left: var(--glass-border);
      backdrop-filter: blur(20px);
      padding: 25px;
      display: flex; 
      flex-direction: column; 
      gap: 20px;
      z-index: 20;
      box-shadow: -10px 0 30px rgba(0,0,0,0.5);
    }
    
    .panel { 
      background: rgba(255, 255, 255, 0.02); 
      border-radius: 12px; 
      padding: 18px; 
      border: 1px solid rgba(255, 255, 255, 0.06); 
    }
    
    .panel-head { 
      font-size: 0.8rem; 
      text-transform: uppercase; 
      color: var(--text-dim); 
      margin-bottom: 12px; 
      border-bottom: 1px solid rgba(255, 255, 255, 0.1); 
      padding-bottom: 6px; 
      letter-spacing: 1.5px;
      font-weight: 500;
    }
    
    .data-row { 
      display: flex; 
      justify-content: space-between; 
      margin-bottom: 10px; 
      font-family: monospace; 
      font-size: 0.95rem; 
    }
    
    .data-row:last-child {
      margin-bottom: 0;
    }
    
    .val { 
      color: var(--neon-cyan); 
      font-weight: bold;
      text-shadow: 0 0 5px rgba(0, 243, 255, 0.2);
    }

    /* Plantar Pressure Columns */
    .pressure-vis { 
      display: flex; 
      height: 110px; 
      gap: 15px; 
      align-items: flex-end; 
      justify-content: space-around; 
      margin-top: 10px; 
    }
    
    .p-col-container {
      height: 100%; 
      display: flex; 
      flex-direction: column; 
      width: 28%;
    }
    
    .p-col { 
      flex: 1; 
      background: rgba(255, 255, 255, 0.05); 
      border-radius: 6px; 
      position: relative; 
      overflow: hidden; 
      border: 1px solid rgba(255, 255, 255, 0.1);
    }
    
    .p-level { 
      position: absolute; 
      bottom: 0; 
      left: 0; 
      right: 0; 
      background: linear-gradient(to top, #0088ff, var(--neon-cyan)); 
      transition: height 0.1s ease-out; 
    }
    
    .p-label { 
      text-align: center; 
      font-size: 0.75rem; 
      margin-top: 6px; 
      color: var(--text-dim); 
      letter-spacing: 1px;
      font-weight: 500;
    }

    /* Control Panel Buttons */
    .btn-group {
      display: flex;
      gap: 10px;
      margin-top: 8px;
    }

    .btn {
      flex: 1;
      padding: 10px 14px;
      background: linear-gradient(135deg, rgba(0, 243, 255, 0.1) 0%, rgba(0, 100, 255, 0.15) 100%);
      border: 1px solid rgba(0, 243, 255, 0.4);
      border-radius: 6px;
      color: var(--text-main);
      font-family: 'Exo 2', sans-serif;
      font-weight: 500;
      font-size: 0.75rem;
      letter-spacing: 1px;
      text-transform: uppercase;
      cursor: pointer;
      transition: all 0.3s;
    }

    .btn:hover {
      background: linear-gradient(135deg, rgba(0, 243, 255, 0.25) 0%, rgba(0, 100, 255, 0.3) 100%);
      border-color: var(--neon-cyan);
      box-shadow: 0 0 12px rgba(0, 243, 255, 0.3);
      transform: translateY(-1px);
    }

    .btn:active {
      transform: translateY(0);
    }

    .btn-sec {
      background: rgba(255, 255, 255, 0.04);
      border-color: rgba(255, 255, 255, 0.15);
      color: var(--text-dim);
    }

    .btn-sec:hover {
      background: rgba(255, 255, 255, 0.08);
      border-color: rgba(255, 255, 255, 0.3);
      color: #ffffff;
      box-shadow: none;
    }

    #debug-log {
      max-height: 80px;
      overflow-y: auto;
      font-family: monospace;
      font-size: 0.7rem;
      color: #00ff66;
      background: rgba(0,0,0,0.3);
      padding: 8px;
      border-radius: 6px;
      border: 1px solid rgba(0, 255, 100, 0.1);
      scrollbar-width: none;
    }
    
    #debug-log::-webkit-scrollbar {
      display: none;
    }

    /* RESPONSIVE LAYOUT */
    @media (max-width: 1024px) {
      body { 
        height: auto; 
        overflow: auto; 
      }
      main { 
        flex-direction: column; 
      }
      #stage { 
        height: 50vh; 
        min-height: 400px;
        flex: none; 
        width: 100%; 
      }
      .health-rail { 
        position: static; 
        height: auto; 
        flex-wrap: nowrap; 
        overflow-x: auto; 
        width: 100%; 
        padding: 20px;
        background: var(--bg-core);
      }
      .sidebar { 
        width: 100%; 
        border-left: none;
        border-top: var(--glass-border);
      }
    }
  </style>
</head>
<body>

  <header>
    <div class="brand">HYBIX <span>MEDICAL</span></div>
    <div class="badge-container">
      <div id="status-badge" class="status-pill offline">DISCONNECTED</div>
    </div>
  </header>

  <main>
    <div id="stage">
      <div class="stage-overlay">
        <div class="stat-label">Total Steps</div>
        <div class="big-stat" id="ui-steps">0</div>
        <div class="stat-label" style="margin-top: 15px;">Live Activity</div>
        <div class="badge-activity" id="ui-activity">IDLE</div>
      </div>
    </div>

    <!-- 10 MEDICAL CARDS SCROLL -->
    <div class="health-rail" id="card-rail">
      <!-- Cards dynamically injected by JS -->
    </div>

    <aside class="sidebar">
      <div class="panel">
        <div class="panel-head">Live Sensor Telemetry</div>
        <div class="data-row"><span>ACC X (Roll)</span> <span id="ui-ax" class="val">0.00</span></div>
        <div class="data-row"><span>ACC Y (Pitch)</span> <span id="ui-ay" class="val">0.00</span></div>
        <div class="data-row"><span>ACC Z (Impact)</span> <span id="ui-az" class="val">0.00</span></div>
        <div class="data-row"><span>Sensor Temp</span> <span id="ui-tmp" class="val">-- °C</span></div>
      </div>

      <div class="panel">
        <div class="panel-head">Plantar Pressure</div>
        <div class="pressure-vis">
          <div class="p-col-container">
            <div class="p-col"><div class="p-level" id="fill-toe"></div></div>
            <div class="p-label">TOE</div>
          </div>
          <div class="p-col-container">
            <div class="p-col"><div class="p-level" id="fill-mid"></div></div>
            <div class="p-label">MID</div>
          </div>
          <div class="p-col-container">
            <div class="p-col"><div class="p-level" id="fill-heel"></div></div>
            <div class="p-label">HEEL</div>
          </div>
        </div>
      </div>

      <div class="panel">
        <div class="panel-head">System Controls</div>
        <div class="btn-group">
          <button id="btn-sim" class="btn">Start Sim</button>
          <button id="btn-reset" class="btn btn-sec">Reset Steps</button>
        </div>
        <div style="margin-top: 12px; font-size: 0.75rem; color: var(--text-dim); display:flex; justify-content:space-between;">
          <span>Mode: <strong id="ui-mode-text" style="color: var(--neon-cyan)">AUTO</strong></span>
          <span>Latency: <strong id="ui-latency" style="color: var(--neon-green)">0ms</strong></span>
        </div>
      </div>
      
      <div class="panel" style="flex: 1; display:flex; flex-direction:column; min-height: 120px;">
        <div class="panel-head">Terminal Log</div>
        <div id="debug-log" style="flex: 1;">System diagnostics initializing...</div>
      </div>
    </aside>
  </main>

  <script type="module">
    import * as THREE from 'three';
    import { OrbitControls } from 'three/addons/controls/OrbitControls.js';

    // === DEFINITIONS ===
    const CARDS_DATA = [
      { id: 'pronation', title: 'Excessive Pronation', desc: 'Inward foot roll detected. Risk of flat feet & shin splints.', icon: '↘️' },
      { id: 'supination', title: 'Supination', desc: 'Outward roll. High arch strain and ankle instability risk.', icon: '↗️' },
      { id: 'impact', title: 'High Impact Strike', desc: 'Severe heel strike force. Potential knee/joint damage.', icon: '💥' },
      { id: 'rhythm', title: 'Gait Arrhythmia', desc: 'Irregular step timing. Sign of fatigue or favoring one leg.', icon: '〰️' },
      { id: 'stability', title: 'Postural Instability', desc: 'Balance micro-tremors detected while standing.', icon: '⚖️' },
      { id: 'drag', title: 'Toe Drag', desc: 'Insufficient foot clearance during swing phase.', icon: '🦶' },
      { id: 'immobility', title: 'Sedentary Warning', desc: 'Prolonged inactivity affects lower limb circulation.', icon: '🛑' },
      { id: 'temp', title: 'Thermal Stress', desc: 'Shoe internal temp is elevated. Check for friction/inflammation.', icon: '🔥' },
      { id: 'cadence', title: 'Cadence Rating', desc: 'Step rate is efficient and within healthy limits.', icon: '✅' },
      { id: 'form', title: 'General Form', desc: 'Walking posture appears within normal range.', icon: '🏃' }
    ];

    // === STATE ===
    const state = {
      h: 0, m: 0, t: 0,
      ax: 0, ay: 0, az: 1.0,
      tmp: 0,
      steps: 0,
      activity: 'IDLE'
    };

    let scene, camera, renderer, shoeGroup;
    let toeMat, midMat, heelMat, accentMat;
    let toeMesh, midMesh, heelMesh;
    let lastMsgTime = 0;

    // === SIMULATION GLOBALS ===
    let simInterval = null;
    let simTime = 0;
    let isSimulating = false;
    let userSimOverride = false;

    // === STEP DETECTION STATE ===
    let heelDown = false;
    let lastStepTime = 0;
    const STEP_THRESHOLD_HIGH = 1400; // Trigger high threshold
    const STEP_THRESHOLD_LOW = 400;   // Trigger low release threshold
    const MIN_STEP_INTERVAL = 380;   // Min interval between steps (ms)

    // === INITIALIZE DIAGNOSTIC CARDS ===
    const cardRail = document.getElementById('card-rail');
    CARDS_DATA.forEach(c => {
      const card = document.createElement('div');
      card.className = 'health-card';
      card.id = `card-${c.id}`;
      card.innerHTML = `
        <div>
          <div class="hc-title">${c.title}</div>
          <div class="hc-desc">${c.desc}</div>
        </div>
        <div class="hc-icon">${c.icon}</div>
      `;
      cardRail.appendChild(card);
    });

    // === SYSTEM TERMINAL LOG ===
    function log(msg) {
       const el = document.getElementById('debug-log');
       if (el) {
         const timeStr = new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit', second: '2-digit' });
         el.innerHTML = `[${timeStr}] ${msg}<br>${el.innerHTML}`;
       }
       console.log(msg);
    }

    // === 3D ENGINE ===
    function init3D() {
      const container = document.getElementById('stage');
      scene = new THREE.Scene();
      
      // Fog & Cyber Lights
      scene.fog = new THREE.FogExp2(0x03070f, 0.07);
      
      const ambient = new THREE.HemisphereLight(0xffffff, 0x050c18, 0.4);
      scene.add(ambient);

      // Primary Cyber Cyan light
      const dirLight = new THREE.DirectionalLight(0x00f3ff, 1.8);
      dirLight.position.set(4, 8, 4);
      dirLight.castShadow = true;
      scene.add(dirLight);

      // Secondary Neon Pink rim light
      const rimLight = new THREE.SpotLight(0xff00c8, 2.5);
      rimLight.position.set(-6, 2, -6);
      scene.add(rimLight);

      camera = new THREE.PerspectiveCamera(40, container.offsetWidth / container.offsetHeight, 0.1, 100);
      camera.position.set(5, 2.5, 5);
      camera.lookAt(0, 0, 0);

      renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
      renderer.setSize(container.offsetWidth, container.offsetHeight);
      renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
      renderer.shadowMap.enabled = true;
      container.appendChild(renderer.domElement);

      const controls = new OrbitControls(camera, renderer.domElement);
      controls.enableDamping = true;
      controls.dampingFactor = 0.05;
      controls.autoRotate = true; 
      controls.autoRotateSpeed = 0.4;
      
      // Constraint Orbit Controls
      controls.minDistance = 3.5;
      controls.maxDistance = 10;
      controls.minPolarAngle = 0.2;
      controls.maxPolarAngle = Math.PI / 2 - 0.05; // Prevent moving below grid

      // === PROCEDURAL "CYBER" HOLOGRAPHIC SHOE ===
      shoeGroup = new THREE.Group();

      // Materials
      const bodyMat = new THREE.MeshStandardMaterial({
        color: 0x0c223a,
        roughness: 0.3,
        metalness: 0.8,
        transparent: true,
        opacity: 0.45,
        side: THREE.DoubleSide
      });

      const wireframeMat = new THREE.MeshBasicMaterial({
        color: 0x00f3ff,
        wireframe: true,
        transparent: true,
        opacity: 0.3
      });

      accentMat = new THREE.MeshStandardMaterial({ 
        color: 0x00f3ff, 
        emissive: 0x00f3ff, 
        emissiveIntensity: 0.6 
      });
      
      // Dynamic Sensor Materials
      const sensorBaseColor = new THREE.Color(0x00f3ff);
      toeMat = new THREE.MeshStandardMaterial({ color: sensorBaseColor, emissive: sensorBaseColor, emissiveIntensity: 0.1, roughness: 0.1 });
      midMat = new THREE.MeshStandardMaterial({ color: sensorBaseColor, emissive: sensorBaseColor, emissiveIntensity: 0.1, roughness: 0.1 });
      heelMat = new THREE.MeshStandardMaterial({ color: sensorBaseColor, emissive: sensorBaseColor, emissiveIntensity: 0.1, roughness: 0.1 });

      // Holographic geometry generator
      function addHoloPart(geometry, x, y, z, rx=0, ry=0, rz=0) {
        const mesh = new THREE.Mesh(geometry, bodyMat);
        const wire = new THREE.Mesh(geometry, wireframeMat);
        wire.scale.setScalar(1.006); // scaled up slightly to prevent z-fighting
        
        const partGroup = new THREE.Group();
        partGroup.add(mesh);
        partGroup.add(wire);
        partGroup.position.set(x, y, z);
        partGroup.rotation.set(rx, ry, rz);
        shoeGroup.add(partGroup);
      }

      // 1. Sleek Outsole Segment
      const soleGeo = new THREE.BoxGeometry(4.0, 0.15, 1.5, 4, 1, 2);
      addHoloPart(soleGeo, 0, 0.075, 0);

      // 2. Anatomical segments
      const heelGeo = new THREE.BoxGeometry(1.2, 0.9, 1.3, 2, 2, 2);
      addHoloPart(heelGeo, 1.2, 0.525, 0);

      const archGeo = new THREE.BoxGeometry(1.4, 0.75, 1.2, 2, 2, 2);
      addHoloPart(archGeo, 0.1, 0.45, 0);

      const toeBoxGeo = new THREE.BoxGeometry(1.3, 0.45, 1.1, 2, 2, 2);
      addHoloPart(toeBoxGeo, -1.15, 0.3, 0);

      const collarGeo = new THREE.CylinderGeometry(0.48, 0.55, 0.7, 16, 2);
      addHoloPart(collarGeo, 0.7, 0.9, 0, 0, 0, -0.2);

      // 3. Glowing Circuit Stripe (along midsole)
      const stripeGeo = new THREE.BoxGeometry(3.6, 0.03, 1.52);
      const stripe = new THREE.Mesh(stripeGeo, accentMat);
      stripe.position.set(0, 0.085, 0);
      shoeGroup.add(stripe);

      // 4. Flat Sensor Pads
      const sensorGeom = new THREE.CylinderGeometry(0.3, 0.3, 0.04, 24);
      const heelSensorGeom = new THREE.CylinderGeometry(0.35, 0.35, 0.04, 24);

      toeMesh = new THREE.Mesh(sensorGeom, toeMat);
      toeMesh.position.set(-1.2, 0.17, 0);
      shoeGroup.add(toeMesh);

      midMesh = new THREE.Mesh(sensorGeom, midMat);
      midMesh.position.set(0.0, 0.17, 0);
      shoeGroup.add(midMesh);

      heelMesh = new THREE.Mesh(heelSensorGeom, heelMat);
      heelMesh.position.set(1.2, 0.17, 0);
      shoeGroup.add(heelMesh);

      scene.add(shoeGroup);
      
      // Cyber Ground Grid
      const grid = new THREE.GridHelper(24, 24, 0x00f3ff, 0x11223a);
      grid.position.y = 0;
      grid.material.transparent = true;
      grid.material.opacity = 0.2;
      scene.add(grid);

      // Handle Resizing
      window.addEventListener('resize', () => {
        camera.aspect = container.offsetWidth / container.offsetHeight;
        camera.updateProjectionMatrix();
        renderer.setSize(container.offsetWidth, container.offsetHeight);
      });

      // RENDER LOOP
      function animate() {
        requestAnimationFrame(animate);
        controls.update();

        // Map MPU X/Y angles to shoe group orientation
        const targetX = state.ay * 1.3; 
        const targetZ = -state.ax * 1.3;
        
        // Damping rotations
        shoeGroup.rotation.x += (targetX - shoeGroup.rotation.x) * 0.15;
        shoeGroup.rotation.z += (targetZ - shoeGroup.rotation.z) * 0.15;

        renderer.render(scene, camera);
      }
      animate();
    }

    // === STEP DETECTION LOGIC ===
    function detectStep(heelVal) {
      const now = Date.now();
      if (!heelDown && heelVal > STEP_THRESHOLD_HIGH) {
        if (now - lastStepTime > MIN_STEP_INTERVAL) {
          state.steps++;
          heelDown = true;
          lastStepTime = now;
          
          // Pop effect on step display
          const el = document.getElementById('ui-steps');
          if (el) {
            el.style.transform = 'scale(1.2)';
            el.style.color = 'var(--neon-green)';
            setTimeout(() => {
              el.style.transform = 'scale(1)';
              el.style.color = '#ffffff';
            }, 180);
          }
        }
      } else if (heelDown && heelVal < STEP_THRESHOLD_LOW) {
        heelDown = false;
      }
    }

    // === TELEMETRY & UI UPDATING ===
    function updateUI() {
      // Numerical updates
      document.getElementById('ui-ax').innerText = state.ax.toFixed(2);
      document.getElementById('ui-ay').innerText = state.ay.toFixed(2);
      document.getElementById('ui-az').innerText = state.az.toFixed(2);
      document.getElementById('ui-tmp').innerText = state.tmp.toFixed(1) + " °C";
      document.getElementById('ui-steps').innerText = state.steps;
      document.getElementById('ui-activity').innerText = state.activity;

      // Pressure visualization
      updateSensor(state.t, 'fill-toe', toeMat, toeMesh);
      updateSensor(state.m, 'fill-mid', midMat, midMesh);
      updateSensor(state.h, 'fill-heel', heelMat, heelMesh);

      // Diagnostic rules
      runMedicalDiagnosis();
    }

    function updateSensor(val, barId, mat, mesh) {
      // 0-3000 calibration scale
      const pct = Math.min((val / 3000) * 100, 100); 
      const el = document.getElementById(barId);
      if (el) {
        el.style.height = pct + '%';
        if (val > 1500) {
          el.style.background = 'linear-gradient(to top, var(--neon-red), var(--neon-pink))';
        } else {
          el.style.background = 'linear-gradient(to top, #0088ff, var(--neon-cyan))';
        }
      }

      // Dynamic Color & Emissive Scale
      const scaleVal = Math.min(val / 3000, 1.0);
      const startColor = new THREE.Color(0x00f3ff);
      const endColor = new THREE.Color(0xff0055);
      
      mat.color.copy(startColor).lerp(endColor, scaleVal);
      mat.emissive.copy(startColor).lerp(endColor, scaleVal);
      mat.emissiveIntensity = 0.15 + (scaleVal * 1.5);
      
      // Dynamic Scaling based on pressure
      if (mesh) {
        const shapePulse = 1.0 + (scaleVal * 0.2);
        mesh.scale.set(shapePulse, 1.0 + (scaleVal * 0.4), shapePulse);
      }
    }

    // === DIAGNOSTIC SYSTEM ===
    function runMedicalDiagnosis() {
      const { ax, ay, az, h, m, t, steps } = state;
      const motionMag = Math.abs(ax) + Math.abs(ay) + Math.abs(az - 1.0); // subtract gravity

      // Reset card highlights
      document.querySelectorAll('.health-card').forEach(c => {
        c.className = 'health-card';
      });

      // 1. Lateral Roll Diagnostics (ay maps to pitch, ax maps to roll)
      if (ax > 0.35) {
        highlightCard('supination', 'warning');
      } else if (ax < -0.35) {
        highlightCard('pronation', 'warning');
      } else {
        highlightCard('form', 'good');
      }

      // 2. High Impact Strike
      if (az > 2.0 || h > 3400) {
        highlightCard('impact', 'warning');
      }

      // 3. Activity State Machine
      if (motionMag > 1.2) {
        state.activity = "RUNNING";
        highlightCard('cadence', 'good');
        highlightCard('immobility', 'good');
      } else if (motionMag > 0.3) {
        state.activity = "WALKING";
        highlightCard('cadence', 'good');
        highlightCard('immobility', 'good');
      } else {
        state.activity = "IDLE";
        if (steps < 5) {
          highlightCard('immobility', 'warning');
        }
        
        // Tremor / Standing Instability detection
        if (motionMag > 0.08 && motionMag < 0.25) {
          highlightCard('stability', 'warning');
        }
      }

      // 4. Overheating
      if (state.tmp > 37.0) {
        highlightCard('temp', 'warning');
      }

      // 5. Swing phase toe drag detection
      if (state.activity === 'WALKING' && t > 1800 && h < 200) {
        highlightCard('drag', 'warning');
      }
    }

    function highlightCard(id, state) {
      const card = document.getElementById('card-' + id);
      if (card) {
        card.classList.add(state);
      }
    }

    // === OFFLINE SIMULATION CONTROLLERS ===
    function toggleSimulation() {
      if (isSimulating) {
        stopSimulation();
      } else {
        startSimulation();
      }
    }

    function startSimulation() {
      if (isSimulating) return;
      isSimulating = true;
      userSimOverride = true;
      document.getElementById('btn-sim').innerText = "Pause Sim";
      document.getElementById('btn-sim').className = "btn btn-sec";
      document.getElementById('status-badge').className = 'status-pill sim';
      document.getElementById('status-badge').innerText = 'SIMULATOR ON';
      document.getElementById('ui-mode-text').innerText = "MANUAL SIM";
      log("Manual Simulation Mode Activated");

      simInterval = setInterval(() => {
        simTime += 0.04;
        
        // Simulating standard gait cycle (duration ~ 1.2s at 30 FPS)
        const cycle = (simTime * 2.5) % (Math.PI * 2);
        
        let h = 0, m = 0, t = 0;
        let ax = 0, ay = 0, az = 1.0;
        
        // 1. Heel strike phase
        if (cycle < 1.6) {
          const ratio = cycle / 1.6;
          h = Math.sin(ratio * Math.PI) * 2600;
          az = 1.0 + Math.sin(ratio * Math.PI) * 1.2;
          ay = -0.15 * Math.sin(ratio * Math.PI); // slight backward pitch
        }
        // 2. Midstance phase
        if (cycle > 0.8 && cycle < 2.8) {
          const ratio = (cycle - 0.8) / 2.0;
          m = Math.sin(ratio * Math.PI) * 1900;
        }
        // 3. Toe off push phase
        if (cycle > 1.8 && cycle < 3.8) {
          const ratio = (cycle - 1.8) / 2.0;
          t = Math.sin(ratio * Math.PI) * 2200;
          ay = 0.22 * Math.sin(ratio * Math.PI); // forward pitch
        }
        // 4. Swing phase
        if (cycle > 3.8) {
          // sensors near zero
          az = 0.8;
          ay = -0.05;
        }

        // Add accelerometer oscillations (roll)
        ax = Math.sin(simTime) * 0.1;
        
        // Inject sensor noise
        state.h = Math.round(Math.max(0, h + (Math.random() - 0.5) * 60));
        state.m = Math.round(Math.max(0, m + (Math.random() - 0.5) * 60));
        state.t = Math.round(Math.max(0, t + (Math.random() - 0.5) * 60));
        
        state.ax = ax;
        state.ay = ay;
        state.az = az;
        state.tmp = 31.8 + Math.sin(simTime * 0.05) * 0.4;
        
        // Feed step detector
        detectStep(state.h);
        
        updateUI();
      }, 33);
    }

    function stopSimulation() {
      if (!isSimulating) return;
      isSimulating = false;
      userSimOverride = false;
      clearInterval(simInterval);
      document.getElementById('btn-sim').innerText = "Start Sim";
      document.getElementById('btn-sim').className = "btn";
      document.getElementById('status-badge').className = 'status-pill offline';
      document.getElementById('status-badge').innerText = 'DISCONNECTED';
      document.getElementById('ui-mode-text').innerText = "AUTO";
      log("Manual Simulation Stopped");
    }

    function resetStepCounter() {
      state.steps = 0;
      updateUI();
      log("Reset step counter");
    }

    // === WEBSOCKET CLIENT CORE ===
    const wsUrl = `ws://${window.location.hostname}:81`;
    let ws;
    let reconnectTimer;

    function connectWS() {
      log("Establishing websocket: " + wsUrl);
      ws = new WebSocket(wsUrl);

      ws.onopen = () => {
        log("WebSocket Connected");
        
        // Stop simulation if running (unless user overrides)
        if (isSimulating && !userSimOverride) {
          stopSimulation();
        }
        
        document.getElementById('status-badge').className = 'status-pill connected';
        document.getElementById('status-badge').innerText = 'CONNECTED';
        document.getElementById('ui-mode-text').innerText = "HARDWARE";
      };

      ws.onmessage = (e) => {
        try {
          const now = Date.now();
          if (lastMsgTime > 0) {
            document.getElementById('ui-latency').innerText = (now - lastMsgTime) + "ms";
          }
          lastMsgTime = now;

          // Parse JSON package
          const d = JSON.parse(e.data);
          state.h = d.h; 
          state.m = d.m; 
          state.t = d.t;
          state.ax = d.ax; 
          state.ay = d.ay; 
          state.az = d.az;
          state.tmp = d.tmp;
          
          // If we received actual hardware messages, shutdown sim auto
          if (isSimulating && !userSimOverride) {
            stopSimulation();
          }

          // Detect steps & update UI
          detectStep(state.h);
          updateUI();
        } catch (err) {
          // Parsing failure
        }
      };

      ws.onerror = (e) => {
        log("WebSocket error encountered");
      };

      ws.onclose = (e) => {
        log("WebSocket closed (Code: " + e.code + "). Reconnect in 2s.");
        document.getElementById('status-badge').className = 'status-pill offline';
        document.getElementById('status-badge').innerText = 'DISCONNECTED';
        document.getElementById('ui-latency').innerText = "0ms";
        
        // Automatically start simulation to keep UI active
        if (!isSimulating && !userSimOverride) {
          autoSimulate();
        }
        
        setTimeout(connectWS, 2000);
      };
    }

    function autoSimulate() {
      isSimulating = true;
      document.getElementById('status-badge').className = 'status-pill sim';
      document.getElementById('status-badge').innerText = 'AUTO SIMULATOR';
      document.getElementById('ui-mode-text').innerText = "AUTO SIM";
      log("WebSocket Offline: Running Auto-simulation");
      
      simInterval = setInterval(() => {
        simTime += 0.04;
        const cycle = (simTime * 2.5) % (Math.PI * 2);
        
        let h = 0, m = 0, t = 0;
        let ax = 0, ay = 0, az = 1.0;
        
        if (cycle < 1.6) {
          const ratio = cycle / 1.6;
          h = Math.sin(ratio * Math.PI) * 2600;
          az = 1.0 + Math.sin(ratio * Math.PI) * 1.2;
          ay = -0.15 * Math.sin(ratio * Math.PI);
        }
        if (cycle > 0.8 && cycle < 2.8) {
          const ratio = (cycle - 0.8) / 2.0;
          m = Math.sin(ratio * Math.PI) * 1900;
        }
        if (cycle > 1.8 && cycle < 3.8) {
          const ratio = (cycle - 1.8) / 2.0;
          t = Math.sin(ratio * Math.PI) * 2200;
          ay = 0.22 * Math.sin(ratio * Math.PI);
        }
        if (cycle > 3.8) {
          az = 0.8;
          ay = -0.05;
        }
        ax = Math.sin(simTime) * 0.1;
        
        state.h = Math.round(Math.max(0, h + (Math.random() - 0.5) * 60));
        state.m = Math.round(Math.max(0, m + (Math.random() - 0.5) * 60));
        state.t = Math.round(Math.max(0, t + (Math.random() - 0.5) * 60));
        state.ax = ax;
        state.ay = ay;
        state.az = az;
        state.tmp = 32.1 + Math.sin(simTime * 0.03) * 0.3;
        
        detectStep(state.h);
        updateUI();
      }, 33);
    }

    // Bind event listeners
    document.getElementById('btn-sim').addEventListener('click', toggleSimulation);
    document.getElementById('btn-reset').addEventListener('click', resetStepCounter);

    // SYSTEM BOOT
    try {
      init3D();
      // Ensure canvas adapts size
      setTimeout(() => { window.dispatchEvent(new Event('resize')); }, 500);
    } catch(e) { 
      log("3D Engine Init Error: " + e.message); 
    }
    
    // Start WebSocket Connection
    connectWS();

  </script>
</body>
</html>
)rawliteral";

// ==========================================
// ARDUINO SETUP
// ==========================================

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n--- HYBIX PRO SMART SHOES ---");

  // I2C bus setup with custom pins
  Wire.begin(PIN_SDA, PIN_SCL);
  Serial.println("I2C wire bus initialized.");

  // Init MPU6050 sensor
  if (!mpu.begin()) {
    Serial.println("ERROR: MPU6050 init failure! Verify wire connection.");
    while (1) {
      delay(10);
    }
  }
  Serial.println("MPU6050 sensor online.");
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_10_HZ);

  // Set ADC pin attenuation for FSR read safety (0 - 3.3V range)
  pinMode(FSR_HEEL, INPUT);
  pinMode(FSR_MID, INPUT);
  pinMode(FSR_TOE, INPUT);

  // Connect to Local Access Point
  Serial.printf("Connecting to WiFi: %s", ssid);
  WiFi.begin(ssid, password);
  
  int connCounter = 0;
  while (WiFi.status() != WL_CONNECTED && connCounter < 30) {
    delay(500);
    Serial.print(".");
    connCounter++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("Local IP Address: ");
    Serial.println(WiFi.localIP());
    WiFi.setSleep(false); // Low latency packet transmission
  } else {
    Serial.println("\nWiFi connection failed! Booting standalone.");
  }

  // Setup Web Server Routes
  server.on("/", []() { 
    server.send(200, "text/html", index_html); 
  });
  server.begin();
  Serial.println("Web server started on Port 80.");

  // WebSocket Server Setup
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.println("WebSocket server active on Port 81.");
}

void loop() {
  server.handleClient();
  webSocket.loop();
  
  // High-performance broadcast rate (30 FPS -> 33ms interval)
  static unsigned long lastBroadcastTime = 0;
  if (millis() - lastBroadcastTime >= 33) {
    lastBroadcastTime = millis();
    broadcastSensorData();
  }
}

void broadcastSensorData() {
  // Read analog values from FSR pressure pads (12-bit ADC on ESP32: 0 - 4095)
  int heel = analogRead(FSR_HEEL);
  int mid = analogRead(FSR_MID);
  int toe = analogRead(FSR_TOE);
  
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Normalize accelerometer readings roughly to Gs (divide by 9.80665)
  float ax = a.acceleration.x / 9.80665f;
  float ay = a.acceleration.y / 9.80665f;
  float az = a.acceleration.z / 9.80665f;

  // Print FSR debugging data once per second to prevent serial bottlenecking
  static unsigned long lastSerialPrint = 0;
  if (millis() - lastSerialPrint >= 1000) {
    lastSerialPrint = millis();
    Serial.printf("Telemetry Broadcast - FSR [ H: %d | M: %d | T: %d ] | Accel [ X: %.2f | Y: %.2f | Z: %.2f ] | Temp: %.1f C\n", 
                  heel, mid, toe, ax, ay, az, temp.temperature);
  }

  // Assemble minified JSON package
  snprintf(jsonBuffer, sizeof(jsonBuffer),
           "{\"h\":%d,\"m\":%d,\"t\":%d,\"ax\":%.2f,\"ay\":%.2f,\"az\":%.2f,\"tmp\":%.1f}",
           heel, mid, toe, ax, ay, az, temp.temperature);
           
  webSocket.broadcastTXT(jsonBuffer);
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("Client [%u] disconnected.\n", num);
      break;
    case WStype_CONNECTED: {
      IPAddress ip = webSocket.remoteIP(num);
      Serial.printf("Client [%u] connected from %d.%d.%d.%d\n", num, ip[0], ip[1], ip[2], ip[3]);
      break;
    }
    default:
      break;
  }
}
