// ============================================================================
// sim/platform/main.js — Browser Simulation Runner (Fixed 50 Hz / 20 ms Loop)
// Connects BrowserHAL + Lab Controls + VH96 Cardputer Adv panel to engine.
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

  // Populate quick socket dropdowns (TX-0..TX-5, RX-A..RX-F)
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

  // Tabs (VH96 Manual / GM Solutions / Serial Log)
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
      empty.textContent = 'Patchboard empty — click 2 sockets on TX/RX or use quick patch below.';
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
    inp.tiltPitchDeg = 0;
    inp.tiltRollDeg = 0;
    tiltKeys.clear();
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

  // --- 2-Axis Box Tilt Keys (Stage 4 Labyrinth: simulates physically tilting the bomb) ---
  // WASD always; arrow keys also map to tilt while the Labyrinth stage is active
  // (the rotary encoder is idle there). Rate is capped at 34°/s — slower than the
  // HARD nitroglycerine guard threshold (35°/s) so gentle play never strikes.
  const TILT_RATE_DEG_S = 34;
  const RETURN_RATE_MULT = 1.5;
  const tiltKeys = new Set(); // 'pitch+','pitch-','roll+','roll-'
  let pitchTilt = 0, rollTilt = 0;

  const ARROW_TILT = { ArrowUp: 'pitch-', ArrowDown: 'pitch+', ArrowLeft: 'roll-', ArrowRight: 'roll+' };
  function tiltKeyDown(code) {
    if (code === 'KeyW') tiltKeys.add('pitch-');
    else if (code === 'KeyS') tiltKeys.add('pitch+');
    else if (code === 'KeyA') tiltKeys.add('roll-');
    else if (code === 'KeyD') tiltKeys.add('roll+');
    else if (engine.stage === BombSim.StageId.LABYRINTH && ARROW_TILT[code]) tiltKeys.add(ARROW_TILT[code]);
  }
  function tiltKeyUp(code) {
    if (code === 'KeyW') tiltKeys.delete('pitch-');
    else if (code === 'KeyS') tiltKeys.delete('pitch+');
    else if (code === 'KeyA') tiltKeys.delete('roll-');
    else if (code === 'KeyD') tiltKeys.delete('roll+');
    else if (ARROW_TILT[code]) tiltKeys.delete(ARROW_TILT[code]);
  }

  // Called once per fixed 20 ms tick: ramps pitch/roll while a key is held,
  // springs back to level on release, and feeds the nitro guard honestly.
  function applyTiltRamp(dtMs) {
    if (engine.phase !== BombSim.GamePhase.RUNNING) return;
    const dt = dtMs / 1000;
    const step = TILT_RATE_DEG_S * dt;
    // Per-axis net direction from currently held keys — a held key must WIN
    // over the decay path, so compute the direction FIRST, then either ramp
    // or decay on that axis (never both in the same tick).
    const pitchDir = (tiltKeys.has('pitch-') ? -1 : 0) + (tiltKeys.has('pitch+') ? 1 : 0);
    const rollDir  = (tiltKeys.has('roll-') ? -1 : 0) + (tiltKeys.has('roll+') ? 1 : 0);

    pitchTilt = pitchDir !== 0
      ? Math.max(-30, Math.min(30, pitchTilt + pitchDir * step))
      : pitchTilt - Math.sign(pitchTilt) * Math.min(Math.abs(pitchTilt), step * RETURN_RATE_MULT);
    rollTilt = rollDir !== 0
      ? Math.max(-30, Math.min(30, rollTilt + rollDir * step))
      : rollTilt - Math.sign(rollTilt) * Math.min(Math.abs(rollTilt), step * RETURN_RATE_MULT);

    inp.tiltPitchDeg = pitchTilt;
    inp.tiltRollDeg = rollTilt;
    if (pitchDir !== 0 || rollDir !== 0) {
      inp.angularRateDegS = Math.max(inp.angularRateDegS, 10);
    }
  }

  // Tap a slider track from the keyboard (digits double as keypad keys elsewhere)
  function tapSliderTrack(trackIdx) {
    const rect = BombSim.sliderTrackRect(trackIdx);
    inp.coreTouch.x = Math.round(rect.x + rect.w / 2);
    inp.coreTouch.y = Math.round(rect.y + rect.h / 2);
    inp.coreTouch.tapped = true;
  }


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
      if (!(engine.phase === BombSim.GamePhase.RUNNING &&
            engine.stage === BombSim.StageId.LABYRINTH)) {
        inp.encoderDelta += 1;
      }
      tiltKeyDown(e.code);
    } else if (e.key === 'ArrowLeft') {
      e.preventDefault();
      if (!(engine.phase === BombSim.GamePhase.RUNNING &&
            engine.stage === BombSim.StageId.LABYRINTH)) {
        inp.encoderDelta -= 1;
      }
      tiltKeyDown(e.code);
    } else if (e.key === 'ArrowUp' || e.key === 'ArrowDown') {
      e.preventDefault();
      tiltKeyDown(e.code);
    } else if (e.key.toLowerCase() === 'r') {
      inp.simonBtnPressed[0] = true;
    } else if (e.key.toLowerCase() === 'y') {
      inp.simonBtnPressed[1] = true;
    } else if (e.key.toLowerCase() === 'b') {
      inp.simonBtnPressed[2] = true;
    } else if (e.key >= '0' && e.key <= '9') {
      if (engine.phase === BombSim.GamePhase.RUNNING &&
          engine.stage === BombSim.StageId.SLIDERS &&
          e.key >= '1' && e.key <= '3') {
        tapSliderTrack(parseInt(e.key, 10) - 1);
      }
      inp.keypadKeyPressed = e.key;
    } else if (e.key === 'Backspace' || e.key === '*') {
      inp.keypadKeyPressed = '*';
    } else if (e.key === 'Enter' || e.key === '#') {
      inp.keypadKeyPressed = '#';
    } else if (['KeyW', 'KeyA', 'KeyS', 'KeyD'].includes(e.code)) {
      tiltKeyDown(e.code);
    }
  });
  window.addEventListener('keyup', e => {
    if (e.code === 'Space') {
      e.preventDefault();
      inp.morseBtnDown = false;
      hal.dom.morseBtn.classList.remove('pressed');
    } else {
      tiltKeyUp(e.code);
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
      const safe = engine.config.difficulty.imuSafeRateDegS;
      oledScreen.innerHTML = `<div class="oled-hidden">Flip/tilt box slowly (&ge; 50°, &lt; ${safe}°/s)<br/>to inspect bottom-corner OLED</div>`;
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

    try {
      while (accumMs >= BombSim.TICK_MS) {
        applyTiltRamp(BombSim.TICK_MS);
        engine.tick(inp, out, BombSim.TICK_MS);
        BombSim.clearEdgeInputs(inp);
        window.__simTicks = (window.__simTicks || 0) + 1;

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
    } catch (err) {
      // Surface loop crashes instead of silently freezing the simulation
      console.error('SIM LOOP CRASH:', err && err.stack || err);
      try {
        const pre = document.createElement('pre');
        pre.style.color = '#ff3b3b';
        pre.textContent = 'SIM LOOP CRASH: ' + ((err && err.stack) || String(err));
        cheatContainer.prepend(pre);
      } catch (_) {}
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
