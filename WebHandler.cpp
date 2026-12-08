#include "WebHandler.h"
#include <WiFi.h>

WebHandler webHandler;

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP32-S3 Audio Spectrum & Event Analyzer</title>
<style>
:root {
  --bg: #12151c;
  --card: #1c2230;
  --card-border: #2c3547;
  --accent: #00e5ff;
  --accent-glow: rgba(0, 229, 255, 0.3);
  --success: #00e676;
  --warning: #ffb300;
  --danger: #ff5252;
  --text: #e0e6ed;
  --text-muted: #8b9bb4;
}
* { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
body { background: var(--bg); color: var(--text); padding: 16px; min-height: 100vh; }
.container { max-width: 950px; margin: 0 auto; }
header { display: flex; justify-content: space-between; align-items: center; padding-bottom: 16px; border-bottom: 1px solid var(--card-border); margin-bottom: 16px; flex-wrap: wrap; gap: 10px; }
h1 { font-size: 1.4rem; color: #fff; font-weight: 600; }
.badge { padding: 4px 10px; border-radius: 12px; font-size: 0.75rem; font-weight: 600; text-transform: uppercase; }
.badge-ap { background: #f57c00; color: #fff; }
.badge-sta { background: var(--success); color: #000; }
.badge-mqtt-on { background: #00b0ff; color: #000; }
.badge-mqtt-off { background: #555; color: #aaa; }

.tabs { display: flex; gap: 8px; margin-bottom: 16px; overflow-x: auto; padding-bottom: 4px; }
.tab-btn { background: var(--card); border: 1px solid var(--card-border); color: var(--text-muted); padding: 8px 16px; border-radius: 8px; cursor: pointer; font-size: 0.9rem; font-weight: 500; transition: all 0.2s; white-space: nowrap; }
.tab-btn:hover { color: #fff; border-color: var(--accent); }
.tab-btn.active { background: var(--accent); color: #000; font-weight: 600; border-color: var(--accent); }

.tab-content { display: none; }
.tab-content.active { display: block; }

.card { background: var(--card); border: 1px solid var(--card-border); border-radius: 12px; padding: 18px; margin-bottom: 16px; }
.card-title { font-size: 1.05rem; font-weight: 600; color: #fff; margin-bottom: 12px; display: flex; align-items: center; justify-content: space-between; }

.metrics-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 12px; margin-bottom: 16px; }
.metric-box { background: rgba(0,0,0,0.25); border-radius: 8px; padding: 12px; border: 1px solid var(--card-border); }
.metric-label { font-size: 0.8rem; color: var(--text-muted); margin-bottom: 4px; }
.metric-value { font-size: 1.6rem; font-weight: 700; color: var(--accent); }
.metric-unit { font-size: 0.85rem; color: var(--text-muted); margin-left: 2px; }

.meter-container { height: 16px; background: #0a0d14; border-radius: 8px; overflow: hidden; margin-top: 8px; position: relative; border: 1px solid #232b3a; }
.meter-fill { height: 100%; width: 0%; background: linear-gradient(90deg, var(--success) 60%, var(--warning) 85%, var(--danger) 100%); transition: width 0.08s ease; }

.spectrum-canvas { width: 100%; height: 220px; background: #0a0d14; border-radius: 8px; border: 1px solid #232b3a; display: block; }

.events-list { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 10px; }
.event-card { background: rgba(0,0,0,0.3); border: 1px solid var(--card-border); border-radius: 8px; padding: 12px; transition: all 0.2s; }
.event-card.active { border-color: var(--success); background: rgba(0, 230, 118, 0.12); box-shadow: 0 0 12px rgba(0,230,118,0.3); }
.event-name { font-weight: 600; font-size: 0.95rem; margin-bottom: 4px; }
.event-status { font-size: 0.8rem; font-weight: bold; }
.event-status.active { color: var(--success); }
.event-status.inactive { color: var(--text-muted); }

.form-group { margin-bottom: 14px; }
label { display: block; font-size: 0.85rem; color: var(--text-muted); margin-bottom: 6px; }
input[type="text"], input[type="password"], input[type="number"], select { width: 100%; padding: 10px; background: #0f131a; border: 1px solid var(--card-border); border-radius: 6px; color: #fff; font-size: 0.9rem; }
input:focus, select:focus { outline: none; border-color: var(--accent); }
.checkbox-label { display: flex; align-items: center; gap: 8px; cursor: pointer; color: #fff; font-size: 0.95rem; }
.checkbox-label input { width: 18px; height: 18px; cursor: pointer; }

.rule-box { border: 1px solid var(--card-border); border-radius: 8px; padding: 14px; margin-bottom: 14px; background: rgba(0,0,0,0.2); }
.grid-2 { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
.grid-4 { display: grid; grid-template-columns: repeat(auto-fit, minmax(130px, 1fr)); gap: 10px; }

.btn { padding: 10px 20px; border-radius: 6px; font-size: 0.9rem; font-weight: 600; cursor: pointer; border: none; transition: 0.2s; }
.btn-primary { background: var(--accent); color: #000; }
.btn-primary:hover { filter: brightness(1.15); box-shadow: 0 0 10px var(--accent-glow); }
.btn-danger { background: var(--danger); color: #fff; margin-left: 10px; }

#toast { position: fixed; bottom: 20px; right: 20px; padding: 12px 20px; border-radius: 8px; font-weight: 600; display: none; z-index: 1000; box-shadow: 0 4px 12px rgba(0,0,0,0.5); }
.toast-success { background: var(--success); color: #000; }
.toast-error { background: var(--danger); color: #fff; }
</style>
</head>
<body>
<div class="container">
  <header>
    <div>
      <h1>ESP32-S3 Audio Analyse</h1>
      <div style="font-size:0.8rem; color:var(--text-muted); margin-top:4px;">INMP441 I2S &bull; FFT &bull; RMS &bull; MQTT &bull; Pattern Detection</div>
    </div>
    <div style="display:flex; gap:8px; align-items:center;">
      <span id="badgeNet" class="badge">Laden...</span>
      <span id="badgeMqtt" class="badge">MQTT</span>
      <span id="wsStatus" style="font-size:0.75rem; color:var(--text-muted);">WS: Verbunden</span>
    </div>
  </header>

  <div class="tabs">
    <button class="tab-btn active" onclick="showTab('tab-live')">Live Monitor</button>
    <button class="tab-btn" onclick="showTab('tab-rules')">Mustererkennung</button>
    <button class="tab-btn" onclick="showTab('tab-mqtt')">MQTT Konfig</button>
    <button class="tab-btn" onclick="showTab('tab-wifi')">WLAN / AP</button>
    <button class="tab-btn" onclick="showTab('tab-audio')">Audio & Pins</button>
  </div>

  <!-- TAB LIVE MONITOR -->
  <div id="tab-live" class="tab-content active">
    <div class="metrics-grid">
      <div class="metric-box">
        <div class="metric-label">Signalpegel (dBFS)</div>
        <div class="metric-value"><span id="valDbfs">-90.0</span><span class="metric-unit">dBFS</span></div>
        <div class="meter-container"><div id="meterDbfs" class="meter-fill"></div></div>
      </div>
      <div class="metric-box">
        <div class="metric-label">RMS Linear</div>
        <div class="metric-value"><span id="valRms">0.0000</span></div>
        <div class="meter-container"><div id="meterRms" class="meter-fill" style="background:var(--accent);"></div></div>
      </div>
      <div class="metric-box">
        <div class="metric-label">Dominante Frequenz (Peak)</div>
        <div class="metric-value"><span id="valPeakFreq">0</span><span class="metric-unit">Hz</span></div>
        <div style="font-size:0.75rem; color:var(--text-muted); margin-top:8px;">Peak-Mag: <span id="valPeakMag">0.00</span></div>
      </div>
    </div>

    <div class="card">
      <div class="card-title">
        <span>Echtzeit Frequenzspektrum (8 B&auml;nder)</span>
        <span style="font-size:0.75rem; color:var(--text-muted);" id="sampleRateLabel">16 kHz / 512 FFT</span>
      </div>
      <canvas id="spectrumCanvas" class="spectrum-canvas"></canvas>
    </div>

    <div class="card">
      <div class="card-title">Erkannte Ger&auml;uschmuster (Digitale Auswertung)</div>
      <div id="eventsList" class="events-list">
        <!-- Injected dynamically -->
      </div>
    </div>
  </div>

  <!-- TAB MUSTERERKENNUNG -->
  <div id="tab-rules" class="tab-content">
    <div class="card">
      <div class="card-title">Mustererkennungs-Regeln (z. B. Waschmaschine)</div>
      <p style="font-size:0.85rem; color:var(--text-muted); margin-bottom:16px;">
        Definieren Sie Profile anhand von Frequenzb&auml;ndern und Schwellwerten. Ein Zustand gilt als erkannt, wenn die Bedingungen f&uuml;r die angegebene Anzahl an Zyklen kontinuierlich erf&uuml;llt sind.
      </p>
      <form id="rulesForm">
        <div id="rulesContainer"></div>
        <button type="button" class="btn btn-primary" onclick="saveConfig()">Einstellungen speichern</button>
      </form>
    </div>
  </div>

  <!-- TAB MQTT -->
  <div id="tab-mqtt" class="tab-content">
    <div class="card">
      <div class="card-title">MQTT Broker Einstellungen</div>
      <form id="mqttForm">
        <div class="form-group">
          <label class="checkbox-label">
            <input type="checkbox" id="mqtt_enabled"> MQTT Versand aktivieren
          </label>
        </div>
        <div class="grid-2">
          <div class="form-group">
            <label>Broker Host / IP</label>
            <input type="text" id="mqtt_server" placeholder="192.168.1.100">
          </div>
          <div class="form-group">
            <label>Broker Port</label>
            <input type="number" id="mqtt_port" placeholder="1883">
          </div>
        </div>
        <div class="grid-2">
          <div class="form-group">
            <label>Benutzername (optional)</label>
            <input type="text" id="mqtt_user">
          </div>
          <div class="form-group">
            <label>Passwort (optional)</label>
            <input type="password" id="mqtt_pass">
          </div>
        </div>
        <div class="form-group">
          <label>MQTT Topic</label>
          <input type="text" id="mqtt_topic" placeholder="sensors/esp32mic">
        </div>
        <button type="button" class="btn btn-primary" onclick="saveConfig()">MQTT Speichern</button>
      </form>
    </div>
  </div>

  <!-- TAB WLAN -->
  <div id="tab-wifi" class="tab-content">
    <div class="card">
      <div class="card-title">WLAN Konfiguration (Client &amp; Access Point)</div>
      <form id="wifiForm">
        <h3 style="font-size:0.95rem; color:var(--accent); margin-bottom:10px;">WLAN Verbindung (Station)</h3>
        <div class="grid-2">
          <div class="form-group">
            <label>WLAN SSID</label>
            <input type="text" id="wifi_ssid" placeholder="MeinHeimWLAN">
          </div>
          <div class="form-group">
            <label>WLAN Passwort</label>
            <input type="password" id="wifi_password">
          </div>
        </div>
        <div class="grid-2">
          <div class="form-group">
            <label>Statische IP (optional, leer f&uuml;r DHCP)</label>
            <input type="text" id="wifi_ip" placeholder="z.B. 192.168.1.50">
          </div>
          <div class="form-group">
            <label>Gateway</label>
            <input type="text" id="wifi_gateway" placeholder="z.B. 192.168.1.1">
          </div>
        </div>
        <div class="grid-2">
          <div class="form-group">
            <label>Subnetzmaske</label>
            <input type="text" id="wifi_subnet" placeholder="255.255.255.0">
          </div>
          <div class="form-group">
            <label>DNS-Server (optional)</label>
            <input type="text" id="wifi_dns" placeholder="192.168.1.1">
          </div>
        </div>

        <h3 style="font-size:0.95rem; color:var(--accent); margin-top:10px; margin-bottom:10px;">Access-Point Fallback</h3>
        <div class="grid-2">
          <div class="form-group">
            <label>AP SSID (wenn kein WLAN erreichbar)</label>
            <input type="text" id="ap_ssid" placeholder="ESP32-AudioSensor-AP">
          </div>
          <div class="form-group">
            <label>AP Passwort (mind. 8 Zeichen, leer f&uuml;r offen)</label>
            <input type="password" id="ap_password">
          </div>
        </div>
        <button type="button" class="btn btn-primary" onclick="saveConfig()">WLAN Speichern</button>
        <button type="button" class="btn btn-danger" onclick="rebootDevice()">ESP32 Neustarten</button>
      </form>
    </div>
  </div>

  <!-- TAB AUDIO -->
  <div id="tab-audio" class="tab-content">
    <div class="card">
      <div class="card-title">Audioanalyse &amp; Pinbelegung</div>
      <form id="audioForm">
        <div class="grid-2">
          <div class="form-group">
            <label>Auswerte-Intervall (ms)</label>
            <input type="number" id="sample_interval_ms" min="50" max="5000" step="50">
          </div>
          <div class="form-group">
            <label>FFT Gain / Skalierung</label>
            <input type="number" id="fft_gain" min="0.1" max="20" step="0.1">
          </div>
        </div>
        <h3 style="font-size:0.95rem; color:var(--accent); margin-top:10px; margin-bottom:10px;">INMP441 GPIO Zuweisung</h3>
        <div class="grid-4">
          <div class="form-group">
            <label>SCK (BCLK)</label>
            <input type="number" id="pin_sck">
          </div>
          <div class="form-group">
            <label>WS (LRCLK)</label>
            <input type="number" id="pin_ws">
          </div>
          <div class="form-group">
            <label>SD (DIN)</label>
            <input type="number" id="pin_sd">
          </div>
        </div>
        <button type="button" class="btn btn-primary" onclick="saveConfig()">Audio-Settings Speichern</button>
      </form>
    </div>
  </div>
</div>

<div id="toast"></div>

<script>
const BAND_NAMES = [
  "Sub-Bass (20-100Hz)", "Bass (100-250Hz)", "Low-Mid (250-500Hz)", "Mid (500-1kHz)",
  "High-Mid (1-2kHz)", "Presence (2-4kHz)", "High (4-6kHz)", "Brilliance (6-8kHz)"
];

let globalConfig = null;
let currentBands = [0, 0, 0, 0, 0, 0, 0, 0];
let currentEvents = {};

function showTab(tabId) {
  document.querySelectorAll('.tab-content').forEach(el => el.classList.remove('active'));
  document.querySelectorAll('.tab-btn').forEach(el => el.classList.remove('active'));
  document.getElementById(tabId).classList.add('active');
  event.target.classList.add('active');
}

function showToast(msg, isError = false) {
  const t = document.getElementById('toast');
  t.innerText = msg;
  t.className = isError ? 'toast-error' : 'toast-success';
  t.style.display = 'block';
  setTimeout(() => { t.style.display = 'none'; }, 3500);
}

// Canvas spectrum visualizer
const canvas = document.getElementById('spectrumCanvas');
const ctx = canvas.getContext('2d');

function resizeCanvas() {
  canvas.width = canvas.clientWidth * window.devicePixelRatio;
  canvas.height = canvas.clientHeight * window.devicePixelRatio;
}
window.addEventListener('resize', resizeCanvas);
resizeCanvas();

function drawSpectrum() {
  ctx.clearRect(0, 0, canvas.width, canvas.height);
  const w = canvas.width;
  const h = canvas.height;
  const numBars = currentBands.length;
  const padding = 12 * window.devicePixelRatio;
  const barWidth = (w - (padding * (numBars + 1))) / numBars;

  for (let i = 0; i < numBars; i++) {
    const val = Math.min(Math.max(currentBands[i], 0), 1.0);
    const barHeight = val * (h - 40 * window.devicePixelRatio);
    const x = padding + i * (barWidth + padding);
    const y = h - barHeight - (25 * window.devicePixelRatio);

    // Gradient bar
    const grad = ctx.createLinearGradient(0, y, 0, h);
    grad.addColorStop(0, '#00e5ff');
    grad.addColorStop(1, '#0047ba');
    ctx.fillStyle = grad;
    ctx.beginPath();
    ctx.roundRect(x, y, barWidth, barHeight, [4, 4, 0, 0]);
    ctx.fill();

    // Value text
    ctx.fillStyle = '#8b9bb4';
    ctx.font = `${9 * window.devicePixelRatio}px sans-serif`;
    ctx.textAlign = 'center';
    ctx.fillText(val.toFixed(2), x + barWidth / 2, y - 5);

    // Band label
    const shortLabel = ["Sub", "Bass", "L-Mid", "Mid", "H-Mid", "Pres", "High", "Brill"][i];
    ctx.fillStyle = '#e0e6ed';
    ctx.font = `${10 * window.devicePixelRatio}px sans-serif`;
    ctx.fillText(shortLabel, x + barWidth / 2, h - 8);
  }
}

// WebSocket Connection
let ws;
function connectWebSocket() {
  const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
  ws = new WebSocket(`${protocol}//${window.location.host}/ws`);

  ws.onopen = () => {
    document.getElementById('wsStatus').innerText = 'WS: Verbunden';
    document.getElementById('wsStatus').style.color = 'var(--success)';
  };

  ws.onclose = () => {
    document.getElementById('wsStatus').innerText = 'WS: Getrennt';
    document.getElementById('wsStatus').style.color = 'var(--danger)';
    setTimeout(connectWebSocket, 2000);
  };

  ws.onmessage = (e) => {
    try {
      const data = JSON.parse(e.data);
      if (data.dbfs !== undefined) {
        document.getElementById('valDbfs').innerText = data.dbfs.toFixed(1);
        const dbfsPercent = Math.min(Math.max((data.dbfs + 90) / 90 * 100, 0), 100);
        document.getElementById('meterDbfs').style.width = dbfsPercent + '%';
      }
      if (data.rms !== undefined) {
        document.getElementById('valRms').innerText = data.rms.toFixed(4);
        const rmsPercent = Math.min(data.rms * 200, 100);
        document.getElementById('meterRms').style.width = rmsPercent + '%';
      }
      if (data.peak_freq !== undefined) {
        document.getElementById('valPeakFreq').innerText = Math.round(data.peak_freq);
      }
      if (data.peak_mag !== undefined) {
        document.getElementById('valPeakMag').innerText = data.peak_mag.toFixed(2);
      }
      if (data.bands && Array.isArray(data.bands)) {
        currentBands = data.bands;
        drawSpectrum();
      }
      if (data.events) {
        currentEvents = data.events;
        updateEventsDisplay();
      }
    } catch (err) {}
  };
}

function updateEventsDisplay() {
  const container = document.getElementById('eventsList');
  if (!globalConfig) return;

  let html = '';
  for (let i = 0; i < 4; i++) {
    const r = globalConfig.rules[i];
    if (r && r.enabled) {
      const isActive = currentEvents[r.name] === true;
      html += `
        <div class="event-card ${isActive ? 'active' : ''}">
          <div class="event-name">${r.name}</div>
          <div class="event-status ${isActive ? 'active' : 'inactive'}">
            ${isActive ? '&#9679; AKTIV ERKANNT' : '&#9675; Inaktiv'}
          </div>
        </div>
      `;
    }
  }
  if (html === '') {
    html = '<div style="color:var(--text-muted); font-size:0.85rem;">Keine aktiven Musterregeln konfiguriert.</div>';
  }
  container.innerHTML = html;
}

// Load and Render Configuration
async function loadConfig() {
  try {
    const res = await fetch('/api/config');
    globalConfig = await res.json();

    // Populate WiFi
    document.getElementById('wifi_ssid').value = globalConfig.wifi_ssid || '';
    document.getElementById('wifi_password').value = globalConfig.wifi_password || '';
    document.getElementById('wifi_ip').value = globalConfig.wifi_ip || '';
    document.getElementById('wifi_gateway').value = globalConfig.wifi_gateway || '';
    document.getElementById('wifi_subnet').value = globalConfig.wifi_subnet || '';
    document.getElementById('wifi_dns').value = globalConfig.wifi_dns || '';
    document.getElementById('ap_ssid').value = globalConfig.ap_ssid || '';
    document.getElementById('ap_password').value = globalConfig.ap_password || '';

    // Populate MQTT
    document.getElementById('mqtt_enabled').checked = !!globalConfig.mqtt_enabled;
    document.getElementById('mqtt_server').value = globalConfig.mqtt_server || '';
    document.getElementById('mqtt_port').value = globalConfig.mqtt_port || 1883;
    document.getElementById('mqtt_user').value = globalConfig.mqtt_user || '';
    document.getElementById('mqtt_pass').value = globalConfig.mqtt_pass || '';
    document.getElementById('mqtt_topic').value = globalConfig.mqtt_topic || '';

    // Populate Audio
    document.getElementById('sample_interval_ms').value = globalConfig.sample_interval_ms || 300;
    document.getElementById('fft_gain').value = globalConfig.fft_gain || 1.0;
    document.getElementById('pin_sck').value = globalConfig.pin_sck;
    document.getElementById('pin_ws').value = globalConfig.pin_ws;
    document.getElementById('pin_sd').value = globalConfig.pin_sd;

    // Badges
    const badgeNet = document.getElementById('badgeNet');
    if (globalConfig.is_ap) {
      badgeNet.className = 'badge badge-ap';
      badgeNet.innerText = 'AP: ' + globalConfig.ap_ip;
    } else {
      badgeNet.className = 'badge badge-sta';
      badgeNet.innerText = 'IP: ' + globalConfig.sta_ip;
    }

    const badgeMqtt = document.getElementById('badgeMqtt');
    if (globalConfig.mqtt_enabled) {
      badgeMqtt.className = 'badge badge-mqtt-on';
      badgeMqtt.innerText = 'MQTT: ' + (globalConfig.mqtt_connected ? 'Verbunden' : 'Wartet');
    } else {
      badgeMqtt.className = 'badge badge-mqtt-off';
      badgeMqtt.innerText = 'MQTT: Aus';
    }

    // Populate Rules
    renderRulesUI(globalConfig.rules);
    updateEventsDisplay();
  } catch (err) {
    showToast('Fehler beim Laden der Einstellungen', true);
  }
}

function renderRulesUI(rules) {
  const container = document.getElementById('rulesContainer');
  let html = '';
  for (let i = 0; i < 4; i++) {
    const r = rules[i] || {};
    html += `
      <div class="rule-box">
        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:10px;">
          <label class="checkbox-label">
            <input type="checkbox" id="r_${i}_en" ${r.enabled ? 'checked' : ''}>
            <strong>Regel ${i+1}: Aktivieren</strong>
          </label>
          <input type="text" id="r_${i}_nm" value="${r.name || 'Muster ' + (i+1)}" style="max-width:200px; padding:6px 10px;" placeholder="Name (z.B. Waschmaschine)">
        </div>

        <div class="grid-2">
          <div class="form-group">
            <label>Bedingung 1 (Frequenzband &amp; Bereich)</label>
            <select id="r_${i}_b1">
              ${BAND_NAMES.map((name, idx) => `<option value="${idx}" ${r.band1_idx === idx ? 'selected' : ''}>${name}</option>`).join('')}
            </select>
            <div style="display:flex; gap:6px; margin-top:6px;">
              <input type="number" step="0.01" id="r_${i}_b1min" value="${r.band1_min !== undefined ? r.band1_min : 0.05}" placeholder="Min">
              <input type="number" step="0.01" id="r_${i}_b1max" value="${r.band1_max !== undefined ? r.band1_max : 1.0}" placeholder="Max">
            </div>
          </div>

          <div class="form-group">
            <label>Bedingung 2 (Frequenzband &amp; Bereich)</label>
            <select id="r_${i}_b2">
              ${BAND_NAMES.map((name, idx) => `<option value="${idx}" ${r.band2_idx === idx ? 'selected' : ''}>${name}</option>`).join('')}
            </select>
            <div style="display:flex; gap:6px; margin-top:6px;">
              <input type="number" step="0.01" id="r_${i}_b2min" value="${r.band2_min !== undefined ? r.band2_min : 0.02}" placeholder="Min">
              <input type="number" step="0.01" id="r_${i}_b2max" value="${r.band2_max !== undefined ? r.band2_max : 1.0}" placeholder="Max">
            </div>
          </div>
        </div>

        <div class="grid-2">
          <div class="form-group">
            <label>Mindestpegel (dBFS)</label>
            <input type="number" step="1" id="r_${i}_dbfs" value="${r.min_dbfs !== undefined ? r.min_dbfs : -50}">
          </div>
          <div class="form-group">
            <label>Entprellung (aufeinanderfolgende Zyklen)</label>
            <input type="number" min="1" max="50" id="r_${i}_hits" value="${r.min_hits || 3}">
          </div>
        </div>
      </div>
    `;
  }
  container.innerHTML = html;
}

async function saveConfig() {
  const payload = {
    wifi_ssid: document.getElementById('wifi_ssid').value,
    wifi_password: document.getElementById('wifi_password').value,
    wifi_ip: document.getElementById('wifi_ip').value,
    wifi_gateway: document.getElementById('wifi_gateway').value,
    wifi_subnet: document.getElementById('wifi_subnet').value,
    wifi_dns: document.getElementById('wifi_dns').value,
    ap_ssid: document.getElementById('ap_ssid').value,
    ap_password: document.getElementById('ap_password').value,

    mqtt_enabled: document.getElementById('mqtt_enabled').checked,
    mqtt_server: document.getElementById('mqtt_server').value,
    mqtt_port: parseInt(document.getElementById('mqtt_port').value) || 1883,
    mqtt_user: document.getElementById('mqtt_user').value,
    mqtt_pass: document.getElementById('mqtt_pass').value,
    mqtt_topic: document.getElementById('mqtt_topic').value,

    sample_interval_ms: parseInt(document.getElementById('sample_interval_ms').value) || 300,
    fft_gain: parseFloat(document.getElementById('fft_gain').value) || 1.0,
    pin_sck: parseInt(document.getElementById('pin_sck').value),
    pin_ws: parseInt(document.getElementById('pin_ws').value),
    pin_sd: parseInt(document.getElementById('pin_sd').value),

    rules: []
  };

  for (let i = 0; i < 4; i++) {
    payload.rules.push({
      enabled: document.getElementById(`r_${i}_en`).checked,
      name: document.getElementById(`r_${i}_nm`).value,
      band1_idx: parseInt(document.getElementById(`r_${i}_b1`).value),
      band1_min: parseFloat(document.getElementById(`r_${i}_b1min`).value),
      band1_max: parseFloat(document.getElementById(`r_${i}_b1max`).value),
      band2_idx: parseInt(document.getElementById(`r_${i}_b2`).value),
      band2_min: parseFloat(document.getElementById(`r_${i}_b2min`).value),
      band2_max: parseFloat(document.getElementById(`r_${i}_b2max`).value),
      min_dbfs: parseFloat(document.getElementById(`r_${i}_dbfs`).value),
      min_hits: parseInt(document.getElementById(`r_${i}_hits`).value)
    });
  }

  try {
    const res = await fetch('/api/config', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload)
    });
    if (res.ok) {
      showToast('Einstellungen erfolgreich gespeichert!');
      loadConfig();
    } else {
      showToast('Speichern fehlgeschlagen', true);
    }
  } catch (e) {
    showToast('Netzwerkfehler beim Speichern', true);
  }
}

async function rebootDevice() {
  if (confirm('ESP32 wirklich neustarten?')) {
    await fetch('/api/reboot', { method: 'POST' });
    showToast('ESP32 startet neu...');
    setTimeout(() => { location.reload(); }, 6000);
  }
}

window.onload = () => {
  loadConfig();
  connectWebSocket();
};
</script>
</body>
</html>
)rawliteral";

WebHandler::WebHandler()
    : _server(80),
      _ws("/ws"),
      _is_ap_mode(false),
      _last_ws_broadcast(0)
{
}

void WebHandler::onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
    if (type == WS_EVT_CONNECT) {
        Serial.printf("[WebSocket] Client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
    } else if (type == WS_EVT_DISCONNECT) {
        Serial.printf("[WebSocket] Client #%u disconnected\n", client->id());
    }
}

void WebHandler::begin(AppConfig& cfg) {
    // Configure WiFi
    if (strlen(cfg.wifi_ssid) > 0) {
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);

        if (strlen(cfg.wifi_ip) > 0) {
            IPAddress local_ip, gateway, subnet, dns;
            if (local_ip.fromString(cfg.wifi_ip)) {
                gateway.fromString(cfg.wifi_gateway);
                subnet.fromString(cfg.wifi_subnet);
                if (strlen(cfg.wifi_dns) > 0) {
                    dns.fromString(cfg.wifi_dns);
                } else {
                    dns = gateway;
                }
                if (!WiFi.config(local_ip, gateway, subnet, dns)) {
                    Serial.println("[WiFi] STA Static IP Configuration failed!");
                } else {
                    Serial.printf("[WiFi] Configured Static IP: %s, GW: %s, Subnet: %s\n",
                                  cfg.wifi_ip, cfg.wifi_gateway, cfg.wifi_subnet);
                }
            }
        }

        WiFi.begin(cfg.wifi_ssid, cfg.wifi_password);
        Serial.printf("[WiFi] Connecting to %s...\n", cfg.wifi_ssid);

        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && (millis() - start < 12000)) {
            delay(500);
            Serial.print(".");
        }
        Serial.println();
    }

    if (WiFi.status() == WL_CONNECTED) {
        _is_ap_mode = false;
        Serial.printf("[WiFi] Connected! IP: %s, GW: %s, Mask: %s, DNS: %s, RSSI: %d dBm\n",
                      WiFi.localIP().toString().c_str(),
                      WiFi.gatewayIP().toString().c_str(),
                      WiFi.subnetMask().toString().c_str(),
                      WiFi.dnsIP().toString().c_str(),
                      WiFi.RSSI());
    } else {
        // Fallback to Access Point
        _is_ap_mode = true;
        WiFi.mode(WIFI_AP);
        if (strlen(cfg.ap_password) >= 8) {
            WiFi.softAP(cfg.ap_ssid, cfg.ap_password);
        } else {
            WiFi.softAP(cfg.ap_ssid);
        }
        Serial.printf("[WiFi] Started AP '%s' IP: %s\n", cfg.ap_ssid, WiFi.softAPIP().toString().c_str());

        // Captive Portal DNS
        _dns_server.start(53, "*", WiFi.softAPIP());
    }

    // Setup WebServer & WebSocket
    _ws.onEvent([this](AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
        this->onWsEvent(server, client, type, arg, data, len);
    });
    _server.addHandler(&_ws);

    setupRoutes();
    _server.begin();
    Serial.println("[WebServer] HTTP Server started");
}

void WebHandler::setupRoutes() {
    // Serve Web UI
    _server.on("/", HTTP_GET | HTTP_HEAD, [](AsyncWebServerRequest *request) {
        request->send(200, "text/html", INDEX_HTML);
    });

    _server.on("/index.html", HTTP_GET | HTTP_HEAD, [](AsyncWebServerRequest *request) {
        request->send(200, "text/html", INDEX_HTML);
    });

    // Captive Portal Detection Endpoints
    _server.on("/generate_204", HTTP_GET, [this](AsyncWebServerRequest *request) {
        if (_is_ap_mode) {
            request->redirect("http://" + WiFi.softAPIP().toString() + "/");
        } else {
            request->send(204);
        }
    });

    _server.on("/hotspot-detect.html", HTTP_GET, [this](AsyncWebServerRequest *request) {
        if (_is_ap_mode) {
            request->redirect("http://" + WiFi.softAPIP().toString() + "/");
        } else {
            request->send(200, "text/html", INDEX_HTML);
        }
    });

    _server.on("/ncsi.txt", HTTP_GET, [this](AsyncWebServerRequest *request) {
        if (_is_ap_mode) {
            request->redirect("http://" + WiFi.softAPIP().toString() + "/");
        } else {
            request->send(200, "text/plain", "Microsoft NCSI");
        }
    });

    // API: Current status & config
    _server.on("/api/config", HTTP_GET, [this](AsyncWebServerRequest *request) {
        JsonDocument doc;
        doc["is_ap"] = _is_ap_mode;
        doc["sta_ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "";
        doc["ap_ip"] = WiFi.softAPIP().toString();
        doc["rssi"] = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
        doc["free_heap"] = ESP.getFreeHeap();

        doc["wifi_ssid"] = config.wifi_ssid;
        doc["wifi_password"] = config.wifi_password;
        doc["wifi_ip"] = config.wifi_ip;
        doc["wifi_gateway"] = config.wifi_gateway;
        doc["wifi_subnet"] = config.wifi_subnet;
        doc["wifi_dns"] = config.wifi_dns;
        doc["ap_ssid"] = config.ap_ssid;
        doc["ap_password"] = config.ap_password;

        doc["mqtt_enabled"] = config.mqtt_enabled;
        doc["mqtt_server"] = config.mqtt_server;
        doc["mqtt_port"] = config.mqtt_port;
        doc["mqtt_user"] = config.mqtt_user;
        doc["mqtt_pass"] = config.mqtt_pass;
        doc["mqtt_topic"] = config.mqtt_topic;
        doc["mqtt_connected"] = !doc["is_ap"] && config.mqtt_enabled;

        doc["sample_interval_ms"] = config.sample_interval_ms;
        doc["fft_gain"] = config.fft_gain;
        doc["pin_sck"] = config.pin_sck;
        doc["pin_ws"] = config.pin_ws;
        doc["pin_sd"] = config.pin_sd;

        JsonArray rulesArr = doc["rules"].to<JsonArray>();
        for (int i = 0; i < MAX_RULES; i++) {
            JsonObject rObj = rulesArr.add<JsonObject>();
            rObj["enabled"] = config.rules[i].enabled;
            rObj["name"] = config.rules[i].name;
            rObj["band1_idx"] = config.rules[i].band1_idx;
            rObj["band1_min"] = config.rules[i].band1_min;
            rObj["band1_max"] = config.rules[i].band1_max;
            rObj["band2_idx"] = config.rules[i].band2_idx;
            rObj["band2_min"] = config.rules[i].band2_min;
            rObj["band2_max"] = config.rules[i].band2_max;
            rObj["min_dbfs"] = config.rules[i].min_dbfs;
            rObj["min_hits"] = config.rules[i].min_hits;
        }

        String res;
        serializeJson(doc, res);
        request->send(200, "application/json", res);
    });

    // API: Update config
    _server.on("/api/config", HTTP_POST, [](AsyncWebServerRequest *request) {
        // Response will be sent from the body handler once all chunks are received and saved
    }, NULL, [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        if (index == 0) {
            if (request->_tempObject != NULL) {
                delete (String*)request->_tempObject;
                request->_tempObject = NULL;
            }
            if (len < total) {
                String *buf = new String();
                buf->reserve(total + 1);
                buf->concat((const char*)data, len);
                request->_tempObject = buf;
                return;
            }
        } else if (request->_tempObject != NULL) {
            String *buf = (String*)request->_tempObject;
            buf->concat((const char*)data, len);
            if (index + len < total) {
                return; // Wait for further chunks
            }
        }

        const char *json_data = (request->_tempObject != NULL) ? ((String*)request->_tempObject)->c_str() : (const char*)data;
        size_t json_len = (request->_tempObject != NULL) ? ((String*)request->_tempObject)->length() : len;

        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, json_data, json_len);

        if (request->_tempObject != NULL) {
            delete (String*)request->_tempObject;
            request->_tempObject = NULL;
        }

        if (err) {
            Serial.printf("[WebServer] JSON parse error: %s (len: %u, total: %u)\n", err.c_str(), (unsigned)json_len, (unsigned)total);
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"JSON parse error\"}");
            return;
        }

        if (doc["wifi_ssid"].is<const char*>())     strncpy(config.wifi_ssid, doc["wifi_ssid"], sizeof(config.wifi_ssid));
        if (doc["wifi_password"].is<const char*>()) strncpy(config.wifi_password, doc["wifi_password"], sizeof(config.wifi_password));
        if (doc["wifi_ip"].is<const char*>())       strncpy(config.wifi_ip, doc["wifi_ip"], sizeof(config.wifi_ip));
        if (doc["wifi_gateway"].is<const char*>())  strncpy(config.wifi_gateway, doc["wifi_gateway"], sizeof(config.wifi_gateway));
        if (doc["wifi_subnet"].is<const char*>())   strncpy(config.wifi_subnet, doc["wifi_subnet"], sizeof(config.wifi_subnet));
        if (doc["wifi_dns"].is<const char*>())      strncpy(config.wifi_dns, doc["wifi_dns"], sizeof(config.wifi_dns));
        if (doc["ap_ssid"].is<const char*>())       strncpy(config.ap_ssid, doc["ap_ssid"], sizeof(config.ap_ssid));
        if (doc["ap_password"].is<const char*>())   strncpy(config.ap_password, doc["ap_password"], sizeof(config.ap_password));

        if (doc["mqtt_enabled"].is<bool>())         config.mqtt_enabled = doc["mqtt_enabled"];
        if (doc["mqtt_server"].is<const char*>())   strncpy(config.mqtt_server, doc["mqtt_server"], sizeof(config.mqtt_server));
        if (doc["mqtt_port"].is<uint16_t>())        config.mqtt_port = doc["mqtt_port"];
        if (doc["mqtt_user"].is<const char*>())     strncpy(config.mqtt_user, doc["mqtt_user"], sizeof(config.mqtt_user));
        if (doc["mqtt_pass"].is<const char*>())     strncpy(config.mqtt_pass, doc["mqtt_pass"], sizeof(config.mqtt_pass));
        if (doc["mqtt_topic"].is<const char*>())    strncpy(config.mqtt_topic, doc["mqtt_topic"], sizeof(config.mqtt_topic));

        if (doc["sample_interval_ms"].is<uint32_t>()) config.sample_interval_ms = doc["sample_interval_ms"];
        if (doc["fft_gain"].is<float>())              config.fft_gain = doc["fft_gain"];
        if (doc["pin_sck"].is<int8_t>())              config.pin_sck = doc["pin_sck"];
        if (doc["pin_ws"].is<int8_t>())               config.pin_ws = doc["pin_ws"];
        if (doc["pin_sd"].is<int8_t>())               config.pin_sd = doc["pin_sd"];

        if (doc["rules"].is<JsonArray>()) {
            JsonArray arr = doc["rules"];
            for (size_t i = 0; i < arr.size() && i < MAX_RULES; i++) {
                JsonObject rObj = arr[i];
                if (rObj["enabled"].is<bool>())        config.rules[i].enabled = rObj["enabled"];
                if (rObj["name"].is<const char*>())    strncpy(config.rules[i].name, rObj["name"], sizeof(config.rules[i].name));
                if (rObj["band1_idx"].is<uint8_t>())   config.rules[i].band1_idx = rObj["band1_idx"];
                if (rObj["band1_min"].is<float>())     config.rules[i].band1_min = rObj["band1_min"];
                if (rObj["band1_max"].is<float>())     config.rules[i].band1_max = rObj["band1_max"];
                if (rObj["band2_idx"].is<uint8_t>())   config.rules[i].band2_idx = rObj["band2_idx"];
                if (rObj["band2_min"].is<float>())     config.rules[i].band2_min = rObj["band2_min"];
                if (rObj["band2_max"].is<float>())     config.rules[i].band2_max = rObj["band2_max"];
                if (rObj["min_dbfs"].is<float>())      config.rules[i].min_dbfs = rObj["min_dbfs"];
                if (rObj["min_hits"].is<uint8_t>())    config.rules[i].min_hits = rObj["min_hits"];
            }
        }

        config.save();
        Serial.printf("[WebServer] Configuration updated and saved to NVS (MQTT: %s, Server: %s:%u, User: %s)\n",
                      config.mqtt_enabled ? "ON" : "OFF", config.mqtt_server, config.mqtt_port, config.mqtt_user);
        request->send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // API: Reboot
    _server.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest *request) {
        request->send(200, "application/json", "{\"status\":\"rebooting\"}");
        delay(500);
        ESP.restart();
    });
}

void WebHandler::loop() {
    if (_is_ap_mode) {
        _dns_server.processNextRequest();
    }
    _ws.cleanupClients();
}

void WebHandler::broadcastData(const AudioData& data, const PatternDetector& detector, const AppConfig& cfg) {
    if (_ws.count() == 0) return;

    uint32_t now = millis();
    if (now - _last_ws_broadcast < 50) { // Limit WS broadcast to max 20 Hz
        return;
    }
    _last_ws_broadcast = now;

    JsonDocument doc;
    doc["rms"] = serialized(String(data.rms, 4));
    doc["dbfs"] = serialized(String(data.dbfs, 1));
    doc["peak_freq"] = serialized(String(data.peak_freq, 1));
    doc["peak_mag"] = serialized(String(data.peak_magnitude, 2));

    JsonArray bands = doc["bands"].to<JsonArray>();
    for (int i = 0; i < NUM_AUDIO_BANDS; i++) {
        bands.add(serialized(String(data.bands[i], 3)));
    }

    JsonObject ev = doc["events"].to<JsonObject>();
    detector.toJson(ev, cfg);

    String output;
    serializeJson(doc, output);
    _ws.textAll(output);
}
