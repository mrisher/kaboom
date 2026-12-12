// ============================================================================
// sim/platform/main.js — Browser Simulation Runner (Fixed 50 Hz / 20 ms Loop)
// Connects BrowserHAL + Lab Controls + TM-31 Cardputer Adv panel to engine.
// ============================================================================
(function () {
  'use strict';

  const BombSim = window.BombSim;
  const stageEl = document.getElementById('bomb-stage');
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();
  const audioSynth = BombSim.createAudioSynth();
  const engine = BombSim.createGameEngine(0x424f4d42);
  const hal = BombSim.createBrowserHAL(stageEl, audioSynth, inp);

  // --- Side Panel Elements ---
  const btnLidToggle = document.getElementById('btn-lid-toggle');
  const diffSelect = document.getElementById('diff-select');
  const chkVoicePin = document.getElementById('chk-voice-pin');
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
  const selPinA = document.getElementById('sel-pin-a');
  const selPinB = document.getElementById('sel-pin-b');
  const btnAddBridge = document.getElementById('btn-add-bridge');
  const manualContainer = document.getElementById('manual-content');
  const cheatContainer = document.getElementById('cheat-content');
  const serialLog = document.getElementById('serial-log');
  const hapticBadge = document.getElementById('haptic-badge');

  // Populate quick socket dropdowns (0xA1..0xA6, 0xB1..0xB6)
  for (let p = 0; p < 12; p++) {
    const label = BombSim.pinName(p);
    selPinA.add(new Option(label, String(p)));
    selPinB.add(new Option(label, String(p)));
  }
  selPinA.value = '0';
  selPinB.value = '2';

  manualContainer.innerHTML = BombSim.renderExpertManualHtml(engine.config.difficulty);
  seedInput.value = '0x' + engine.config.seed.toString(16).toUpperCase();

  diffSelect.addEventListener('change', () => {
    const diffId = parseInt(diffSelect.value, 10);
    engine.setVoicePinOverride(null);
    engine.reset(engine.config.seed, diffId);
    chkVoicePin.checked = engine.config.voicePin.enabled;
    inp.lidClosed = true;
    resetPhysicalBoard();
    updateLidButton();
    manualContainer.innerHTML = BombSim.renderExpertManualHtml(engine.config.difficulty);
    appendLog(`Switched difficulty -> ${engine.config.difficulty.name} (lid closed to re-arm)`);
  });

  chkVoicePin.checked = engine.config.voicePin.enabled;
  chkVoicePin.addEventListener('change', () => {
    engine.setVoicePinOverride(chkVoicePin.checked);
    appendLog(`NATO Voice Dispatch -> ${chkVoicePin.checked ? 'ENABLED' : 'DISABLED'}`);
  });

  // Tabs (TM-31 Manual / GM Solutions / Serial Log)
  document.querySelectorAll('.tab-btn').forEach(btn => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
      document.querySelectorAll('.tab-pane').forEach(p => p.classList.remove('active'));
      btn.classList.add('active');
      document.getElementById(btn.dataset.tab).classList.add('active');
    });
  });

  // GM Stage Skip buttons (blur on click so Spacebar never re-triggers the button!)
  document.querySelectorAll('.btn-skip').forEach(btn => {
    btn.addEventListener('click', () => {
      btn.blur();
      const targetStage = parseInt(btn.dataset.stage, 10);
      if (inp.lidClosed) {
        inp.lidClosed = false;
        inp.ambientLightLux = 350;
        updateLidButton();
      }
      engine.jumpToStage(targetStage);
      appendLog(`GM SKIP -> Stage ${targetStage + 1}`);
    });
  });

  // Blur any sidebar/topbar button after click so Space/Enter stay dedicated to bomb controls
  document.addEventListener('click', e => {
    if (e.target && e.target.tagName === 'BUTTON') e.target.blur();
  });

  function renderWireTray() {
    const pending = hal.getPendingPin();
    wireTray.innerHTML = '';

    if (pending >= 0) {
      const hint = document.createElement('div');
      hint.className = 'wire-hint';
      hint.textContent = `Holding jumper end in ${BombSim.pinName(pending)} — click a second socket on the faceplate...`;
      wireTray.appendChild(hint);
    }

    if (inp.patchBridges.length === 0) {
      const empty = document.createElement('div');
      empty.className = 'wire-empty';
      empty.textContent = 'Patchboard empty — click 2 sockets on 0xA/0xB or use quick patch below.';
      wireTray.appendChild(empty);
      return;
    }

    inp.patchBridges.forEach((b, idx) => {
      const col = BombSim.JUMPER_COLORS[idx % BombSim.JUMPER_COLORS.length];
      const row = document.createElement('div');
      row.className = 'wire-row';
      row.innerHTML = `
        <span class="wire-dot" style="background:${col}"></span>
        <span class="wire-name">WIRE ${idx + 1}</span>
        <code class="wire-pins">${BombSim.pinName(b.fromPin)} ↔ ${BombSim.pinName(b.toPin)}</code>
        <button type="button" class="mini-btn btn-pull">Remove</button>
      `;
      row.querySelector('.btn-pull').addEventListener('click', () => hal.removeBridgeAt(idx));
      wireTray.appendChild(row);
    });
  }
  hal.setOnPatchUiUpdate(renderWireTray);

  btnAddBridge.addEventListener('click', () => {
    const a = parseInt(selPinA.value, 10);
    const b = parseInt(selPinB.value, 10);
    hal.addBridge(a, b);
  });

  function resetPhysicalBoard() {
    hal.clearPatchBoard();
    renderWireTray();
    tiltSlider.value = '0';
    inp.tiltDeg = 0;
    inp.angularRateDegS = 0;
  }

  function toggleLid() {
    const closing = !inp.lidClosed;
    inp.lidClosed = closing;
    inp.ambientLightLux = closing ? 0 : 350;
    if (closing) {
      engine.tick(inp, out, BombSim.TICK_MS);
      BombSim.clearEdgeInputs(inp);
      seedInput.value = '0x' + engine.config.seed.toString(16).toUpperCase();
      resetPhysicalBoard();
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
    resetPhysicalBoard();
    updateLidButton();
    appendLog(`Loaded custom seed 0x${engine.config.seed.toString(16).toUpperCase()}`);
  });

  btnMute.addEventListener('click', () => {
    audioSynth.setMuted(!audioSynth.isMuted());
    btnMute.textContent = audioSynth.isMuted() ? 'Audio: OFF' : 'Audio: ON';
  });

  // Flip/Tilt Slider (angle-independent nitroglycerine velocity calculation!)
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

  btnJerk.addEventListener('click', () => { jerkInjectMs = 650; });

  // Keyboard shortcuts
  window.addEventListener('keydown', e => {
    if (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT') return;
    if (e.code === 'Space') {
      e.preventDefault();
      if (!e.repeat) inp.morseQuickTap = true;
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
      e.preventDefault();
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
    const featHtml = out.bottomOled.features.map(
      f => `<span class="oled-feat ${f.on ? 'on' : 'off'}">${f.name}${f.on ? '+' : '-'}</span>`
    ).join(' ');
    oledScreen.innerHTML = `
      <div class="oled-yellow">MODEL: ${out.bottomOled.modelLot}</div>
      <div class="oled-blue">${featHtml}</div>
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

      if (out.eventLog.length > 0) out.eventLog.forEach(appendLog);
      if (out.hapticCue) {
        const names = ['IDLE', 'DETENT', 'RELAY', 'STAGE RELAY', 'WARN', 'STRIKE!', 'HEARTBEAT', 'DASH TICK'];
        hapticBadge.textContent = `DRV2605L: ${names[out.hapticCue] || 'PULSE'}`;
        hapticBadge.classList.add('active');
        setTimeout(() => hapticBadge.classList.remove('active'), 220);
      }

      hal.render(out, engine);
      accumMs -= BombSim.TICK_MS;
      uiTickCounter++;
    }

    if (uiTickCounter % 5 === 0) {
      tiltReadout.textContent = `${inp.tiltDeg.toFixed(0)}°`;
      rateReadout.textContent = `${inp.angularRateDegS.toFixed(0)}°/s`;
      rateReadout.classList.toggle('danger', inp.angularRateDegS > engine.config.difficulty.imuSafeRateDegS);
      renderBottomOled();
      cheatContainer.innerHTML = BombSim.renderCheatSheetHtml(engine);
    }

    requestAnimationFrame(loop);
  }

  resetPhysicalBoard();
  updateLidButton();
  engine.tick(inp, out, 0);
  hal.render(out, engine);
  renderBottomOled();
  cheatContainer.innerHTML = BombSim.renderCheatSheetHtml(engine);
  requestAnimationFrame(loop);
})();
