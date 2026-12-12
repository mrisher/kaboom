// ============================================================================
// sim/platform/browser_hal.js — Browser Implementation of BombHAL
// Maps exact bomb_box.scad mm coordinates onto docs/images/faceplate_top.png
// (1400x1000 px, centered at 700,500, scale 5.461 px/mm).
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function mmRectToPct(xMm, yMm, wMm, hMm) {
    const L = BombSim.CAD_LAYOUT;
    const cx = L.CENTER_X_PX + xMm * L.PX_PER_MM;
    const cy = L.CENTER_Y_PX - yMm * L.PX_PER_MM;
    const wp = wMm * L.PX_PER_MM;
    const hp = hMm * L.PX_PER_MM;
    return {
      left:   ((cx - wp / 2) / L.PNG_W) * 100,
      top:    ((cy - hp / 2) / L.PNG_H) * 100,
      width:  (wp / L.PNG_W) * 100,
      height: (hp / L.PNG_H) * 100,
      cxPx: cx,
      cyPx: cy,
    };
  }

  function applyBox(el, rect) {
    el.style.left   = rect.left.toFixed(3) + '%';
    el.style.top    = rect.top.toFixed(3) + '%';
    el.style.width  = rect.width.toFixed(3) + '%';
    el.style.height = rect.height.toFixed(3) + '%';
  }

  function createBrowserHAL(stageEl, audioSynth, inp) {
    const L = BombSim.CAD_LAYOUT;
    const dom = {};

    // Interactive patch editing state
    let selectedWireColor = -1; // Wire currently being re-patched
    let pendingFromPin = -1;    // First socket clicked while re-patching
    let hapticTimer = 0;

    // 1. 4-Digit 7-Segment Clock
    dom.clock = document.createElement('div');
    dom.clock.className = 'hw-widget hw-clock';
    applyBox(dom.clock, mmRectToPct(L.clock.x, L.clock.y, L.clock.w, L.clock.h));
    dom.clock.innerHTML = `<span class="clock-ghost">88:88</span><span class="clock-val">--:--</span>`;
    stageEl.appendChild(dom.clock);

    // 2. 5-LED RGB Strip (Kitronik 35129)
    dom.led5 = document.createElement('div');
    dom.led5.className = 'hw-widget hw-ledbar hw-led5';
    applyBox(dom.led5, mmRectToPct(L.led5.x, L.led5.y, L.led5.w, L.led5.h));
    dom.led5Cells = [];
    for (let i = 0; i < 5; i++) {
      const cell = document.createElement('div');
      cell.className = 'led-cell';
      dom.led5.appendChild(cell);
      dom.led5Cells.push(cell);
    }
    stageEl.appendChild(dom.led5);

    // 3. 10-LED RGB Stick (Grove 31274)
    dom.led10 = document.createElement('div');
    dom.led10.className = 'hw-widget hw-ledbar hw-led10';
    applyBox(dom.led10, mmRectToPct(L.led10.x, L.led10.y, L.led10.w, L.led10.h));
    dom.led10Cells = [];
    for (let i = 0; i < 10; i++) {
      const cell = document.createElement('div');
      cell.className = 'led-cell';
      dom.led10.appendChild(cell);
      dom.led10Cells.push(cell);
    }
    stageEl.appendChild(dom.led10);

    // 4. M5Stack CoreS3 2.0" IPS Screen
    dom.cores3 = document.createElement('div');
    dom.cores3.className = 'hw-widget hw-cores3';
    applyBox(dom.cores3, mmRectToPct(L.cores3.x, L.cores3.y, L.cores3.w, L.cores3.h));
    dom.cores3.innerHTML = `
      <div class="cs3-strikes">
        <span class="strike-box">X</span>
        <span class="strike-box">X</span>
        <span class="strike-box">X</span>
      </div>
      <div class="cs3-status">STANDBY</div>
      <div class="cs3-sub">OPEN LID TO ARM</div>
      <div class="cs3-live">
        <span class="cs3-pin">PIN: ____</span>
        <span class="cs3-morse"></span>
      </div>
      <div class="cs3-mods">
        <span class="mod-pill">PTC</span>
        <span class="mod-pill">SMN</span>
        <span class="mod-pill">SAF</span>
        <span class="mod-pill">MRS</span>
        <span class="mod-pill">PIN</span>
      </div>
    `;
    stageEl.appendChild(dom.cores3);

    // 5. Simon 3x Horizontal Illuminated LED Buttons
    dom.simonBtns = [];
    L.simonBtns.forEach(b => {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = `hw-widget hw-simon-btn simon-${b.name.toLowerCase()}`;
      btn.title = `Simon ${b.name} button (Key: ${b.name[0]})`;
      applyBox(btn, mmRectToPct(b.x, b.y, b.w, b.h));
      btn.addEventListener('pointerdown', e => {
        e.preventDefault();
        inp.simonBtnDown[b.id] = true;
        inp.simonBtnPressed[b.id] = true;
      });
      btn.addEventListener('pointerup', () => { inp.simonBtnDown[b.id] = false; });
      btn.addEventListener('pointerleave', () => { inp.simonBtnDown[b.id] = false; });
      stageEl.appendChild(btn);
      dom.simonBtns.push(btn);
    });

    // 6. 24-LED Circular Ring + Interactive Safe Dial Knob
    dom.ringLeds = [];
    for (let i = 0; i < 24; i++) {
      const angDeg = 90 - i * 15; // 12 o'clock = 0, clockwise
      const angRad = (angDeg * Math.PI) / 180;
      const lx = L.dial.x + L.dial.ringR * Math.cos(angRad);
      const ly = L.dial.y + L.dial.ringR * Math.sin(angRad);
      const pip = document.createElement('div');
      pip.className = 'hw-widget hw-ring-led';
      applyBox(pip, mmRectToPct(lx, ly, 2.3, 4.8));
      pip.style.transform = `rotate(${i * 15}deg)`;
      stageEl.appendChild(pip);
      dom.ringLeds.push(pip);
    }

    dom.dialKnob = document.createElement('div');
    dom.dialKnob.className = 'hw-widget hw-dial-knob';
    dom.dialKnob.title = 'Safe Dial: Scroll wheel, click L/R side, or Left/Right arrow keys';
    applyBox(dom.dialKnob, mmRectToPct(L.dial.x, L.dial.y, L.dial.knobD, L.dial.knobD));
    dom.dialKnob.innerHTML = `<div class="dial-pointer"></div><div class="dial-cap">0</div>`;
    dom.dialKnob.addEventListener('wheel', e => {
      e.preventDefault();
      inp.encoderDelta += (e.deltaY > 0 ? 1 : -1);
    }, { passive: false });
    dom.dialKnob.addEventListener('click', e => {
      const r = dom.dialKnob.getBoundingClientRect();
      const relX = e.clientX - (r.left + r.width / 2);
      inp.encoderDelta += (relX >= 0 ? 1 : -1);
    });
    stageEl.appendChild(dom.dialKnob);

    // 7. FH206 2x6 Patchboard Socket Grid + SVG Jumper Overlay
    dom.patchGrid = document.createElement('div');
    dom.patchGrid.className = 'hw-widget hw-patch-grid';
    applyBox(dom.patchGrid, mmRectToPct(L.patch.x, L.patch.y, L.patch.w, L.patch.h));
    dom.patchSockets = [];
    const socketCentersPx = [];

    for (let row = 0; row < 2; row++) {
      for (let col = 0; col < 6; col++) {
        const pinIdx = row * 6 + col; // 0..5 = A1..A6, 6..11 = B1..B6
        const pinX = L.patch.x + (col - 2.5) * L.patch.pitch;
        const pinY = L.patch.y + (row === 0 ? 1.27 : -1.27);
        const cx = L.CENTER_X_PX + pinX * L.PX_PER_MM;
        const cy = L.CENTER_Y_PX - pinY * L.PX_PER_MM;
        socketCentersPx.push({ x: cx, y: cy });

        const sock = document.createElement('button');
        sock.type = 'button';
        sock.className = 'patch-socket';
        sock.dataset.pin = String(pinIdx);
        sock.title = `Socket ${BombSim.pinName(pinIdx)}`;
        sock.addEventListener('click', () => handleSocketClick(pinIdx));
        dom.patchGrid.appendChild(sock);
        dom.patchSockets.push(sock);
      }
    }
    stageEl.appendChild(dom.patchGrid);

    // SVG layer for curved solid-core jumper wires
    const svgNS = 'http://www.w3.org/2000/svg';
    dom.wireSvg = document.createElementNS(svgNS, 'svg');
    dom.wireSvg.setAttribute('class', 'hw-wire-svg');
    dom.wireSvg.setAttribute('viewBox', `0 0 ${L.PNG_W} ${L.PNG_H}`);
    stageEl.appendChild(dom.wireSvg);

    // 8. Morse 8mm RGB Beacon Dome
    dom.morseLed = document.createElement('div');
    dom.morseLed.className = 'hw-widget hw-morse-led';
    applyBox(dom.morseLed, mmRectToPct(L.morseLed.x, L.morseLed.y, L.morseLed.d, L.morseLed.d));
    stageEl.appendChild(dom.morseLed);

    // 9. Morse TX Mechanical Keycap
    dom.morseBtn = document.createElement('button');
    dom.morseBtn.type = 'button';
    dom.morseBtn.className = 'hw-widget hw-morse-btn';
    dom.morseBtn.title = 'Morse TX Key (Hold short = dot, long = dash; or press SPACE)';
    applyBox(dom.morseBtn, mmRectToPct(L.morseBtn.x, L.morseBtn.y, L.morseBtn.w, L.morseBtn.h));
    dom.morseBtn.innerHTML = `<span class="keycap-inner">TX</span>`;
    dom.morseBtn.addEventListener('pointerdown', e => {
      e.preventDefault();
      inp.morseBtnDown = true;
      dom.morseBtn.classList.add('pressed');
    });
    const releaseMorse = () => {
      inp.morseBtnDown = false;
      dom.morseBtn.classList.remove('pressed');
    };
    dom.morseBtn.addEventListener('pointerup', releaseMorse);
    dom.morseBtn.addEventListener('pointerleave', releaseMorse);
    stageEl.appendChild(dom.morseBtn);

    // 10. 12-Key Capacitive Touch Keypad
    dom.keypad = document.createElement('div');
    dom.keypad.className = 'hw-widget hw-keypad';
    applyBox(dom.keypad, mmRectToPct(L.keypad.x, L.keypad.y, L.keypad.w, L.keypad.h));
    const keys = ['1', '2', '3', '4', '5', '6', '7', '8', '9', '*', '0', '#'];
    keys.forEach(k => {
      const kb = document.createElement('button');
      kb.type = 'button';
      kb.className = 'kp-key' + (k === '*' ? ' kp-clr' : k === '#' ? ' kp-ok' : '');
      kb.textContent = k;
      kb.addEventListener('click', () => {
        inp.keypadKeyPressed = k;
        kb.classList.add('flash');
        setTimeout(() => kb.classList.remove('flash'), 140);
      });
      dom.keypad.appendChild(kb);
    });
    stageEl.appendChild(dom.keypad);

    // 11. Tactical Lid Cover Overlay
    dom.lidCover = document.createElement('div');
    dom.lidCover.className = 'lid-overlay';
    dom.lidCover.innerHTML = `
      <div class="lid-card">
        <div class="lid-badge">MK-S3 // REED SWITCH CLOSED</div>
        <button type="button" class="lid-open-btn">OPEN LID TO ARM</button>
        <p class="lid-hint">Simulates front magnetic reed switch (Port B G9) + LTR-553 light wake</p>
      </div>
    `;
    dom.lidOpenBtn = dom.lidCover.querySelector('.lid-open-btn');
    stageEl.appendChild(dom.lidCover);

    // --- Patchboard interactive logic ---
    let onPatchUiUpdate = null;

    function handleSocketClick(pinIdx) {
      // If we are holding a selected wire, plug into pinIdx
      if (selectedWireColor >= 0) {
        const w = inp.patchWires.find(x => x.colorId === selectedWireColor);
        if (!w) return;
        // Reject if pin is already occupied by another wire
        const occupied = inp.patchWires.some(
          x => x.colorId !== selectedWireColor && (x.fromPin === pinIdx || x.toPin === pinIdx)
        );
        if (occupied) return;

        if (pendingFromPin < 0) {
          pendingFromPin = pinIdx;
          w.fromPin = pinIdx;
          w.toPin = -1;
        } else if (pendingFromPin !== pinIdx) {
          w.fromPin = pendingFromPin;
          w.toPin = pinIdx;
          selectedWireColor = -1;
          pendingFromPin = -1;
          inp.patchChanged = true;
        }
        renderPatchWires();
        if (onPatchUiUpdate) onPatchUiUpdate();
        return;
      }

      // Otherwise, clicking a socket with a wire pulls that wire!
      const w = inp.patchWires.find(x => x.fromPin === pinIdx || x.toPin === pinIdx);
      if (w) {
        pullWire(w.colorId);
      }
    }

    function pullWire(colorId) {
      const w = inp.patchWires.find(x => x.colorId === colorId);
      if (!w) return;
      w.fromPin = -1;
      w.toPin = -1;
      selectedWireColor = -1;
      pendingFromPin = -1;
      inp.patchChanged = true;
      renderPatchWires();
      if (onPatchUiUpdate) onPatchUiUpdate();
    }

    function startRepatch(colorId) {
      const w = inp.patchWires.find(x => x.colorId === colorId);
      if (!w) return;
      w.fromPin = -1;
      w.toPin = -1;
      selectedWireColor = colorId;
      pendingFromPin = -1;
      renderPatchWires();
      if (onPatchUiUpdate) onPatchUiUpdate();
    }

    function renderPatchWires() {
      dom.wireSvg.innerHTML = '';
      dom.patchSockets.forEach(s => {
        s.classList.remove('occupied', 'pending', 'selectable');
        if (selectedWireColor >= 0) s.classList.add('selectable');
      });

      inp.patchWires.forEach(w => {
        const col = BombSim.WIRE_COLORS[w.colorId].hex;
        if (w.fromPin >= 0) {
          dom.patchSockets[w.fromPin].classList.add(w.toPin < 0 ? 'pending' : 'occupied');
        }
        if (w.toPin >= 0) {
          dom.patchSockets[w.toPin].classList.add('occupied');
        }
        if (w.fromPin >= 0 && w.toPin >= 0) {
          const p1 = socketCentersPx[w.fromPin];
          const p2 = socketCentersPx[w.toPin];
          const midX = (p1.x + p2.x) / 2 + (w.colorId - 1.5) * 7;
          const midY = (p1.y + p2.y) / 2 - 22 - w.colorId * 5;

          const path = document.createElementNS(svgNS, 'path');
          path.setAttribute('d', `M ${p1.x} ${p1.y} Q ${midX} ${midY} ${p2.x} ${p2.y}`);
          path.setAttribute('stroke', col);
          path.setAttribute('stroke-width', '5.5');
          path.setAttribute('fill', 'none');
          path.setAttribute('stroke-linecap', 'round');
          path.setAttribute('class', 'jumper-wire');
          path.style.pointerEvents = 'stroke';
          path.style.cursor = 'pointer';
          path.addEventListener('click', () => pullWire(w.colorId));
          dom.wireSvg.appendChild(path);

          // Plug endpoints
          [p1, p2].forEach(pt => {
            const c = document.createElementNS(svgNS, 'circle');
            c.setAttribute('cx', pt.x);
            c.setAttribute('cy', pt.y);
            c.setAttribute('r', '4.2');
            c.setAttribute('fill', col);
            c.setAttribute('stroke', '#111');
            c.setAttribute('stroke-width', '1.4');
            dom.wireSvg.appendChild(c);
          });
        }
      });
    }

    // --- Render OutputState every tick ---
    function render(out, engine) {
      // Lid overlay
      dom.lidCover.classList.toggle('hidden', !inp.lidClosed);

      // Clock
      const txt = out.clockText;
      const sep = out.clockColon ? ':' : ' ';
      const clockVal = dom.clock.querySelector('.clock-val');
      clockVal.textContent = txt.slice(0, 2) + sep + txt.slice(2, 4);
      dom.clock.classList.toggle('urgent', out.clockBlink);

      // 5-LED Strip [0..4] & 10-LED Stick [5..14]
      for (let i = 0; i < 5; i++) {
        const [r, g, b] = out.stripRgb[i];
        const lit = r + g + b > 40;
        dom.led5Cells[i].style.backgroundColor = `rgb(${r},${g},${b})`;
        dom.led5Cells[i].style.boxShadow = lit ? `0 0 10px rgb(${r},${g},${b})` : 'none';
      }
      for (let k = 0; k < 10; k++) {
        const [r, g, b] = out.stripRgb[5 + k];
        const lit = r + g + b > 40;
        dom.led10Cells[k].style.backgroundColor = `rgb(${r},${g},${b})`;
        dom.led10Cells[k].style.boxShadow = lit ? `0 0 10px rgb(${r},${g},${b})` : 'none';
      }

      // CoreS3 screen
      const cs = out.coreScreen;
      const strikeEls = dom.cores3.querySelectorAll('.strike-box');
      strikeEls.forEach((el, idx) => el.classList.toggle('lit', idx < cs.strikes));
      dom.cores3.querySelector('.cs3-status').textContent = cs.statusLine;
      dom.cores3.querySelector('.cs3-sub').textContent = cs.subLine;
      dom.cores3.querySelector('.cs3-pin').textContent = `PIN: ${cs.keypadEntry || '____'}`;
      dom.cores3.querySelector('.cs3-morse').textContent = cs.morseBuffer ? `TX: ${cs.morseBuffer}` : '';
      const modEls = dom.cores3.querySelectorAll('.mod-pill');
      modEls.forEach((el, idx) => el.classList.toggle('solved', !!cs.modulesSolved[idx]));
      dom.cores3.classList.toggle('phase-defused', cs.phase === BombSim.GamePhase.DEFUSED);
      dom.cores3.classList.toggle('phase-exploded', cs.phase === BombSim.GamePhase.EXPLODED);

      // Simon button LEDs
      dom.simonBtns.forEach((btn, idx) => {
        const br = out.simonLed[idx];
        btn.classList.toggle('lit', br > 0.5);
        btn.style.opacity = String(0.65 + br * 0.35);
      });

      // 24-LED Circular Ring + Dial angle
      for (let i = 0; i < 24; i++) {
        const br = out.ringLed[i];
        dom.ringLeds[i].style.opacity = String(Math.max(0.08, br));
        dom.ringLeds[i].style.boxShadow = br > 0.3 ? `0 0 ${Math.round(br * 12)}px rgba(255,255,255,${br})` : 'none';
      }
      dom.dialKnob.querySelector('.dial-pointer').style.transform = `rotate(${engine.safe.pos * 15}deg)`;
      dom.dialKnob.querySelector('.dial-cap').textContent = String(engine.safe.pos);

      // Morse LED & TX Mech Keycap
      const [mr, mg, mb] = out.morseLedRgb;
      const mLit = mr + mg + mb > 50;
      dom.morseLed.style.background = mLit
        ? `radial-gradient(circle at 35% 35%, #fff6d6, rgb(${mr},${mg},${mb}) 55%, rgba(${mr},${mg},${mb},0.35))`
        : 'radial-gradient(circle at 35% 35%, #3a3d45, #1b1d22)';
      dom.morseLed.style.boxShadow = mLit ? `0 0 16px rgb(${mr},${mg},${mb})` : 'none';

      const [br2, bg2, bb2] = out.morseBtnLedRgb;
      const bLit = br2 + bg2 + bb2 > 60;
      dom.morseBtn.style.boxShadow = bLit ? `inset 0 0 14px rgb(${br2},${bg2},${bb2}), 0 0 12px rgb(${br2},${bg2},${bb2})` : '';

      // Sound & Haptic cues
      if (out.soundCue) {
        audioSynth.playSound(out.soundCue);
      }
      if (out.hapticCue) {
        const H = BombSim.HapticEffect;
        const isBig = out.hapticCue === H.STRIKE || out.hapticCue === H.WARNING;
        stageEl.classList.remove('shake-soft', 'shake-hard');
        void stageEl.offsetWidth;
        stageEl.classList.add(isBig ? 'shake-hard' : 'shake-soft');
        clearTimeout(hapticTimer);
        hapticTimer = setTimeout(() => stageEl.classList.remove('shake-soft', 'shake-hard'), isBig ? 320 : 90);
      }
    }

    return {
      dom,
      render,
      renderPatchWires,
      pullWire,
      startRepatch,
      getPatchSelection: () => ({ selectedWireColor, pendingFromPin }),
      clearPatchSelection: () => { selectedWireColor = -1; pendingFromPin = -1; renderPatchWires(); },
      setOnPatchUiUpdate: fn => { onPatchUiUpdate = fn; },
    };
  }

  BombSim.createBrowserHAL = createBrowserHAL;
})(window);
