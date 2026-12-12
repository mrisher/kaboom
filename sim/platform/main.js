// ============================================================================
// sim/platform/main.js — Browser Simulation Runner (Fixed 50 Hz / 20 ms Loop)
// Connects BrowserHAL + Lab Controls + Cardputer Adv panel to BombSim engine.
// ============================================================================
(function () {
  'use strict';

  const BombSim = window.BombSim;
  const stageEl = document.getElementById('bomb-stage');
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();
  const audioSynth = BombSim.createAudioSynth();
  const engine = BombSim.createGameEngine(0x424f4d42);

  // Copy initial jumpers into HAL input
  function syncInitialWires() {
    inp.patchWires = engine.config.initialPatchWires.map(w => ({ ...w }));
    hal.clearPatchSelection();
    renderWireTray();
  }

  const hal = BombSim.createBrowserHAL(stageEl, audioSynth, inp);

  // --- Side Panel Elements ---
  const btnLidToggle = document.getElementById('btn-lid-toggle');
  const seedInput = document.getElementById('seed-input');
  const btnApplySeed = document.getElementById('btn-apply-seed');
  const btnMute = document.getElementById('btn-mute');
  const tiltSlider = document.getElementById('tilt-slider');
  const tiltReadout = document.getElementById('tilt-readout');
  const rateReadout = document.getElementById('rate-readout');
  const btnJerk = document.getElementById('btn-jerk');
  const chkAlwaysOled = document.getElementById('chk-always-oled');
  const oledScreen = document.getElementById('bottom-oled-screen');
  const wireTray = document.getElementById('wire-tray');
  const manualContainer = document.getElementById('manual-content');
  const cheatContainer = document.getElementById('cheat-content');
  const serialLog = document.getElementById('serial-log');
  const hapticBadge = document.getElementById('haptic-badge');

  manualContainer.innerHTML = BombSim.renderExpertManualHtml();
  seedInput.value = '0x' + engine.config.seed.toString(16).toUpperCase();

  // Tabs (Manual / GM Solutions / Serial Log)
  document.querySelectorAll('.tab-btn').forEach(btn => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
      document.querySelectorAll('.tab-pane').forEach(p => p.classList.remove('active'));
      btn.classList.add('active');
      document.getElementById(btn.dataset.tab).classList.add('active');
    });
  });

  // Lid Open/Close controls
  function toggleLid() {
    const closing = !inp.lidClosed;
    inp.lidClosed = closing;
    inp.ambientLightLux = closing ? 0 : 350;
    if (closing) {
      // Tick once immediately so engine resets seed, then resync jumpers
      engine.tick(inp, out, BombSim.TICK_MS);
      BombSim.clearEdgeInputs(inp);
      seedInput.value = '0x' + engine.config.seed.toString(16).toUpperCase();
      syncInitialWires();
      tiltSlider.value = '0';
      inp.tiltDeg = 0;
      inp.angularRateDegS = 0;
    }
    updateLidButton();
  }

  function updateLidButton() {
    btnLidToggle.textContent = inp.lidClosed ? 'Open Lid (Arm)' : 'Close Lid (Reset)';
    btnLidToggle.classList.toggle('armed', !inp.lidClosed);
  }

  btnLidToggle.addEventListener('click', toggleLid);
  hal.dom.lidOpenBtn.addEventListener('click', toggleLid);

  btnApplySeed.addEventListener('click', () => {
    const parsed = parseInt(seedInput.value.trim(), 16) || parseInt(seedInput.value.trim(), 10) || 1;
    engine.reset(parsed >>> 0);
    inp.lidClosed = true;
    inp.tiltDeg = 0;
    tiltSlider.value = '0';
    syncInitialWires();
    updateLidButton();
    appendLog(`Loaded custom seed 0x${engine.config.seed.toString(16).toUpperCase()}`);
  });

  btnMute.addEventListener('click', () => {
    audioSynth.setMuted(!audioSynth.isMuted());
    btnMute.textContent = audioSynth.isMuted() ? 'Audio: OFF' : 'Audio: ON';
  });

  // IMU Tilt Slider (calculates real angular velocity deg/s from slider movement!)
  let prevTilt = 0;
  let tiltChangedAt = performance.now();
  let jerkInjectMs = 0;

  tiltSlider.addEventListener('input', () => {
    const now = performance.now();
    const val = parseFloat(tiltSlider.value);
    const dtS = Math.max(0.016, (now - tiltChangedAt) / 1000);
    const rate = Math.abs(val - prevTilt) / dtS;
    inp.tiltDeg = val;
    inp.angularRateDegS = Math.min(260, rate);
    prevTilt = val;
    tiltChangedAt = now;
  });

  btnJerk.addEventListener('click', () => {
    jerkInjectMs = 650;
  });

  // Wire Tray helper (shows all 4 jumpers + Pull / Re-patch buttons)
  function renderWireTray() {
    const sel = hal.getPatchSelection();
    wireTray.innerHTML = '';
    inp.patchWires.forEach(w => {
      const info = BombSim.WIRE_COLORS[w.colorId];
      const row = document.createElement('div');
      row.className = 'wire-row' + (sel.selectedWireColor === w.colorId ? ' active' : '');
      const statusText = (w.fromPin >= 0 && w.toPin >= 0)
        ? `${BombSim.pinName(w.fromPin)}↔${BombSim.pinName(w.toPin)}`
        : (w.fromPin >= 0 ? `${BombSim.pinName(w.fromPin)}→?` : 'PULLED');
      row.innerHTML = `
        <span class="wire-dot" style="background:${info.hex}"></span>
        <span class="wire-name">${info.name}</span>
        <code class="wire-pins">${statusText}</code>
        <button type="button" class="mini-btn btn-pull">Pull</button>
        <button type="button" class="mini-btn btn-move">${sel.selectedWireColor === w.colorId ? 'Pick 2 pins' : 'Move'}</button>
      `;
      row.querySelector('.btn-pull').addEventListener('click', () => hal.pullWire(w.colorId));
      row.querySelector('.btn-move').addEventListener('click', () => hal.startRepatch(w.colorId));
      wireTray.appendChild(row);
    });
  }
  hal.setOnPatchUiUpdate(renderWireTray);

  // Keyboard shortcuts for ergonomic testing
  window.addEventListener('keydown', e => {
    if (e.target.tagName === 'INPUT') return;
    if (e.code === 'Space') {
      e.preventDefault();
      inp.morseBtnDown = true;
      hal.dom.morseBtn.classList.add('pressed');
    } else if (e.key === 'ArrowRight') {
      e.preventDefault();
      inp.encoderDelta += 1;
    } else if (e.key === 'ArrowLeft') {
      e.preventDefault();
      inp.encoderDelta -= 1;
    } else if (e.key.toLowerCase() === 'r') {
      inp.simonBtnPressed[0] = true;
    } else if (e.key.toLowerCase() === 'y') {
      inp.simonBtnPressed[1] = true;
    } else if (e.key.toLowerCase() === 'b') {
      inp.simonBtnPressed[2] = true;
    } else if (e.key >= '0' && e.key <= '9') {
      inp.keypadKeyPressed = e.key;
    } else if (e.key === 'Backspace' || e.key === '*') {
      inp.keypadKeyPressed = '*';
    } else if (e.key === 'Enter' || e.key === '#') {
      inp.keypadKeyPressed = '#';
    }
  });
  window.addEventListener('keyup', e => {
    if (e.code === 'Space') {
      inp.morseBtnDown = false;
      hal.dom.morseBtn.classList.remove('pressed');
    }
  });

  function appendLog(msg) {
    const line = document.createElement('div');
    line.className = 'log-line';
    const ts = BombSim.formatClock(engine.remainingMs);
    line.textContent = `[${ts.slice(0,2)}:${ts.slice(2)}] ${msg}`;
    serialLog.prepend(line);
    while (serialLog.children.length > 60) serialLog.lastChild.remove();
  }

  function renderBottomOled() {
    const show = out.bottomOled.visible || chkAlwaysOled.checked;
    oledScreen.classList.toggle('dimmed', !show);
    if (!show) {
      oledScreen.innerHTML = `<div class="oled-hidden">Flip/tilt box slowly (&ge; 50°, &lt; 45°/s)<br/>to inspect bottom-corner OLED</div>`;
      return;
    }
    // Build deterministic barcode bars from 32-bit barcodeBits
    let bars = '';
    for (let i = 0; i < 24; i++) {
      const bit = (out.bottomOled.barcodeBits >>> i) & 1;
      bars += `<span style="width:${bit ? 3 : 1.5}px;opacity:${bit ? 1 : 0.35}"></span>`;
    }
    oledScreen.innerHTML = `
      <div class="oled-yellow">SN: ${out.bottomOled.serial}</div>
      <div class="oled-blue">
        <div class="oled-ports">${out.bottomOled.ports.map(p => `[${p}]`).join(' ')}</div>
        <div class="oled-barcode">${bars}</div>
      </div>
    `;
  }

  // --- Fixed 50 Hz (20 ms) Simulation Loop ---
  let lastFrame = performance.now();
  let accumMs = 0;
  let uiTickCounter = 0;

  function loop(now) {
    const frameDt = Math.min(100, now - lastFrame);
    lastFrame = now;
    accumMs += frameDt;

    // Decay slider angular velocity smoothly when user pauses slider
    if (jerkInjectMs > 0) {
      jerkInjectMs = Math.max(0, jerkInjectMs - frameDt);
      inp.angularRateDegS = 145;
    } else if (now - tiltChangedAt > 90) {
      inp.angularRateDegS *= 0.80;
      if (inp.angularRateDegS < 1.0) inp.angularRateDegS = 0;
    }

    while (accumMs >= BombSim.TICK_MS) {
      engine.tick(inp, out, BombSim.TICK_MS);
      BombSim.clearEdgeInputs(inp);

      if (out.eventLog.length > 0) {
        out.eventLog.forEach(appendLog);
      }
      if (out.hapticCue) {
        const names = ['IDLE', 'DETENT', 'TAP', 'SOLVED', 'WARN', 'STRIKE!', 'HEARTBEAT'];
        hapticBadge.textContent = `DRV2605L: ${names[out.hapticCue] || 'PULSE'}`;
        hapticBadge.classList.add('active');
        setTimeout(() => hapticBadge.classList.remove('active'), 220);
      }

      hal.render(out, engine);
      accumMs -= BombSim.TICK_MS;
      uiTickCounter++;
    }

    // Update slower side-panel readouts (~10 Hz)
    if (uiTickCounter % 5 === 0) {
      tiltReadout.textContent = `${inp.tiltDeg.toFixed(0)}°`;
      rateReadout.textContent = `${inp.angularRateDegS.toFixed(0)}°/s`;
      rateReadout.classList.toggle('danger', inp.angularRateDegS > BombSim.GAME_CONFIG.IMU_SAFE_RATE_DEG_S);
      renderBottomOled();
      cheatContainer.innerHTML = BombSim.renderCheatSheetHtml(engine);
    }

    requestAnimationFrame(loop);
  }

  syncInitialWires();
  updateLidButton();
  engine.tick(inp, out, 0);
  hal.render(out, engine);
  renderBottomOled();
  cheatContainer.innerHTML = BombSim.renderCheatSheetHtml(engine);
  requestAnimationFrame(loop);
})();
