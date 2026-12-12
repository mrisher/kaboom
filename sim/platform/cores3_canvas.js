// ============================================================================
// sim/platform/cores3_canvas.js — Diegetic 320x240 CoreS3 CRT Renderer
// Uses simple vector primitives (line, circle, rect, text) designed to port
// directly to M5GFX / LGFX_Sprite on the M5Stack CoreS3 2.0" IPS display.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  /**
   * Draws one of the 6 cryptic schematic glyphs centered at (cx, cy) with radius r.
   * Identical vector geometry is used in the Expert Manual SVG lookup table!
   */
  function drawSimonGlyphCanvas(ctx, glyphId, cx, cy, r) {
    ctx.save();
    ctx.translate(cx, cy);
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    ctx.lineWidth = 4;

    switch (glyphId) {
      case 0: // RETICLE: Circle + crosshair + center dot
        ctx.beginPath();
        ctx.arc(0, 0, r * 0.78, 0, Math.PI * 2);
        ctx.moveTo(-r, 0); ctx.lineTo(-r * 0.35, 0);
        ctx.moveTo(r * 0.35, 0); ctx.lineTo(r, 0);
        ctx.moveTo(0, -r); ctx.lineTo(0, -r * 0.35);
        ctx.moveTo(0, r * 0.35); ctx.lineTo(0, r);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(0, 0, r * 0.14, 0, Math.PI * 2);
        ctx.fill();
        break;

      case 1: // PRISM: Up-triangle + vertical split + top dot
        ctx.beginPath();
        ctx.moveTo(0, -r * 0.65);
        ctx.lineTo(r * 0.85, r * 0.78);
        ctx.lineTo(-r * 0.85, r * 0.78);
        ctx.closePath();
        ctx.moveTo(0, -r * 0.65);
        ctx.lineTo(0, r * 0.78);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(0, -r * 0.92, r * 0.12, 0, Math.PI * 2);
        ctx.fill();
        break;

      case 2: // TRIDENT: Three-prong fork over horizontal bar
        ctx.beginPath();
        ctx.moveTo(-r * 0.65, -r * 0.75); ctx.lineTo(-r * 0.65, r * 0.05); ctx.lineTo(r * 0.65, r * 0.05); ctx.lineTo(r * 0.65, -r * 0.75);
        ctx.moveTo(0, -r * 0.90); ctx.lineTo(0, r * 0.80);
        ctx.moveTo(-r * 0.55, r * 0.52); ctx.lineTo(r * 0.55, r * 0.52);
        ctx.stroke();
        break;

      case 3: // HOURGLASS: Two mirrored triangles meeting at center + side ticks
        ctx.beginPath();
        ctx.moveTo(-r * 0.75, -r * 0.78); ctx.lineTo(r * 0.75, -r * 0.78);
        ctx.lineTo(-r * 0.75, r * 0.78); ctx.lineTo(r * 0.75, r * 0.78);
        ctx.closePath();
        ctx.moveTo(-r * 0.92, 0); ctx.lineTo(-r * 0.45, 0);
        ctx.moveTo(r * 0.45, 0); ctx.lineTo(r * 0.92, 0);
        ctx.stroke();
        break;

      case 4: // COIL: Diamond enclosing horizontal sine/zigzag wave
        ctx.beginPath();
        ctx.moveTo(0, -r * 0.88); ctx.lineTo(r * 0.88, 0);
        ctx.lineTo(0, r * 0.88); ctx.lineTo(-r * 0.88, 0);
        ctx.closePath();
        ctx.moveTo(-r * 0.58, 0);
        ctx.lineTo(-r * 0.30, -r * 0.28);
        ctx.lineTo(0, r * 0.28);
        ctx.lineTo(r * 0.30, -r * 0.28);
        ctx.lineTo(r * 0.58, 0);
        ctx.stroke();
        break;

      case 5: // ORBIT: Slashed circle + two opposite corner dots
      default:
        ctx.beginPath();
        ctx.arc(0, 0, r * 0.68, 0, Math.PI * 2);
        ctx.moveTo(-r * 0.88, r * 0.88); ctx.lineTo(r * 0.88, -r * 0.88);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(-r * 0.72, -r * 0.72, r * 0.14, 0, Math.PI * 2);
        ctx.arc(r * 0.72, r * 0.72, r * 0.14, 0, Math.PI * 2);
        ctx.fill();
        break;
    }

    ctx.restore();
  }

  /**
   * Inline SVG string for the Expert Manual matching drawSimonGlyphCanvas 1:1.
   */
  function simonGlyphSvg(glyphId) {
    const shapes = [
      // 0 RETICLE
      `<circle cx="32" cy="32" r="20"/><line x1="6" y1="32" x2="23" y2="32"/><line x1="41" y1="32" x2="58" y2="32"/><line x1="32" y1="6" x2="32" y2="23"/><line x1="32" y1="41" x2="32" y2="58"/><circle cx="32" cy="32" r="3.5" fill="currentColor"/>`,
      // 1 PRISM
      `<polygon points="32,15 54,52 10,52"/><line x1="32" y1="15" x2="32" y2="52"/><circle cx="32" cy="8" r="3.2" fill="currentColor"/>`,
      // 2 TRIDENT
      `<polyline points="15,12 15,34 49,34 49,12"/><line x1="32" y1="8" x2="32" y2="54"/><line x1="18" y1="46" x2="46" y2="46"/>`,
      // 3 HOURGLASS
      `<polygon points="12,12 52,12 12,52 52,52"/><line x1="6" y1="32" x2="20" y2="32"/><line x1="44" y1="32" x2="58" y2="32"/>`,
      // 4 COIL
      `<polygon points="32,8 56,32 32,56 8,32"/><polyline points="16,32 24,24 32,40 40,24 48,32"/>`,
      // 5 ORBIT
      `<circle cx="32" cy="32" r="18"/><line x1="9" y1="55" x2="55" y2="9"/><circle cx="13" cy="13" r="3.5" fill="currentColor"/><circle cx="51" cy="51" r="3.5" fill="currentColor"/>`,
    ];
    return `<svg class="glyph-svg" viewBox="0 0 64 64" width="38" height="38" fill="none" stroke="currentColor" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round">${shapes[glyphId] || ''}</svg>`;
  }

  function createCoreS3Renderer(canvas) {
    canvas.width = 320;
    canvas.height = 240;
    const ctx = canvas.getContext('2d');

    // Rolling Morse TX oscilloscope trace buffer (80 samples)
    const txHistory = new Array(80).fill(0);

    function drawGrid(color) {
      ctx.strokeStyle = color;
      ctx.lineWidth = 1;
      for (let x = 0; x <= 320; x += 32) {
        ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, 240); ctx.stroke();
      }
      for (let y = 0; y <= 240; y += 30) {
        ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(320, y); ctx.stroke();
      }
    }

    function drawScanlines() {
      ctx.fillStyle = 'rgba(0,0,0,0.18)';
      for (let y = 0; y < 240; y += 3) {
        ctx.fillRect(0, y, 320, 1);
      }
    }

    function drawGlitch(t) {
      ctx.fillStyle = '#05080d';
      ctx.fillRect(0, 0, 320, 240);
      for (let i = 0; i < 22; i++) {
        const y = ((i * 37 + Math.floor(t * 0.4)) % 240);
        const h = 2 + (i % 6);
        ctx.fillStyle = (i % 3 === 0) ? 'rgba(56,189,248,0.45)' : 'rgba(74,222,128,0.35)';
        ctx.fillRect((i * 53) % 80, y, 180 + (i * 29) % 140, h);
      }
      ctx.fillStyle = '#e2e8f0';
      ctx.font = 'bold 16px Menlo, monospace';
      ctx.textAlign = 'center';
      ctx.fillText('RELAY SYNC...', 160, 126);
    }

    function render(d) {
      const Phase = BombSim.GamePhase;
      const Stage = BombSim.StageId;
      const t = d.elapsedMs;

      // Standby / Lid closed -> pitch black
      if (d.phase === Phase.ARMED_CLOSED) {
        ctx.fillStyle = '#030508';
        ctx.fillRect(0, 0, 320, 240);
        return;
      }

      // Brief CRT re-sync static between sequential stages
      if (d.transitionMs > 0) {
        drawGlitch(t);
        drawScanlines();
        return;
      }

      // Background
      ctx.fillStyle = '#040b0e';
      ctx.fillRect(0, 0, 320, 240);

      // Defused screen
      if (d.phase === Phase.DEFUSED) {
        drawGrid('rgba(34, 197, 94, 0.15)');
        ctx.strokeStyle = '#22c55e';
        ctx.lineWidth = 3;
        ctx.beginPath(); ctx.moveTo(16, 120); ctx.lineTo(304, 120); ctx.stroke();
        ctx.fillStyle = '#4ade80';
        ctx.font = 'bold 24px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('DEVICE SAFE', 160, 88);
        ctx.font = '14px Menlo, monospace';
        ctx.fillStyle = '#86efac';
        ctx.fillText('BUS ISOLATED // DISARMED', 160, 162);
        drawScanlines();
        return;
      }

      // Exploded screen
      if (d.phase === Phase.EXPLODED) {
        const pulse = Math.floor(t / 200) % 2 === 0;
        ctx.fillStyle = pulse ? '#2a0505' : '#120202';
        ctx.fillRect(0, 0, 320, 240);
        drawGrid('rgba(239, 68, 68, 0.2)');
        ctx.fillStyle = '#ff3b3b';
        ctx.font = 'bold 28px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('DETONATED', 160, 118);
        ctx.font = '14px Menlo, monospace';
        ctx.fillStyle = '#fca5a5';
        ctx.fillText('CLOSE LID TO RE-ARM', 160, 156);
        drawScanlines();
        return;
      }

      // --- RUNNING: Stage-Specific Diegetic Instrument Screens ---
      if (d.stage === Stage.PATCH) {
        // STAGE 1: Dual-Rail Bus Oscilloscope (shows 24V vs 48V, SHUNT/BYPASS state)
        const is48 = d.busVoltage === 48;
        const waveCol = d.shuntEngaged ? '#38bdf8' : (is48 ? '#f59e0b' : '#22c55e');
        drawGrid('rgba(34, 197, 94, 0.14)');

        // Header telemetry
        ctx.fillStyle = waveCol;
        ctx.font = 'bold 16px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillText(`BUS: ${d.busVoltage}V DC`, 14, 28);
        ctx.textAlign = 'right';
        ctx.fillStyle = '#94a3b8';
        ctx.font = '13px Menlo, monospace';
        ctx.fillText('CH-A / CH-B', 306, 28);

        // Live animated oscilloscope waveform
        const amp = d.shuntEngaged ? 22 : (is48 ? 52 : 34);
        const freq = d.shuntEngaged ? 0.032 : (is48 ? 0.068 : 0.045);
        const speed = d.shuntEngaged ? 0.004 : 0.009;
        ctx.strokeStyle = waveCol;
        ctx.lineWidth = 2.8;
        ctx.shadowColor = waveCol;
        ctx.shadowBlur = 8;
        ctx.beginPath();
        for (let x = 12; x <= 308; x += 3) {
          const jitter = Math.sin(x * 0.23 + t * 0.03) * (d.shuntEngaged ? 2 : 6);
          const y = 120 + Math.sin(x * freq + t * speed) * amp + jitter;
          if (x === 12) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.stroke();
        ctx.shadowBlur = 0;

        // Bottom live circuit rail states (diegetic telemetry)
        ctx.fillStyle = 'rgba(2, 6, 12, 0.75)';
        ctx.fillRect(10, 196, 300, 34);
        ctx.font = 'bold 13px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillStyle = d.shuntEngaged ? '#4ade80' : '#f87171';
        ctx.fillText(`SHUNT:${d.shuntEngaged ? 'LOCK' : 'OPEN'}`, 18, 218);
        ctx.textAlign = 'right';
        ctx.fillStyle = d.bypassEngaged ? '#4ade80' : '#f59e0b';
        ctx.fillText(`BYPASS:${d.bypassEngaged ? 'LOCK' : 'ARMED'}`, 302, 218);

      } else if (d.stage === Stage.SIMON) {
        // STAGE 2: Cryptic Schematic Glyph Screen (Defuser describes glyph to Expert!)
        drawGrid('rgba(56, 189, 248, 0.14)');
        const pulse = 0.85 + 0.15 * Math.sin(t * 0.005);
        const glowCol = d.simonFlashingColor === 0 ? '#ef4444'
          : d.simonFlashingColor === 1 ? '#facc15'
          : d.simonFlashingColor === 2 ? '#3b82f6'
          : '#38bdf8';

        ctx.strokeStyle = glowCol;
        ctx.fillStyle = glowCol;
        ctx.globalAlpha = pulse;
        ctx.shadowColor = glowCol;
        ctx.shadowBlur = 14;
        drawSimonGlyphCanvas(ctx, d.simonGlyphId, 160, 120, 68);
        ctx.shadowBlur = 0;
        ctx.globalAlpha = 1.0;

        // Corner framing brackets (diegetic scope look, NO glyph name!)
        ctx.strokeStyle = 'rgba(56, 189, 248, 0.55)';
        ctx.lineWidth = 2;
        ctx.strokeRect(18, 18, 284, 204);

      } else if (d.stage === Stage.SAFE) {
        // STAGE 3: Seismic / Acoustic Tumbler Resonance Trace
        drawGrid('rgba(250, 204, 21, 0.12)');
        ctx.fillStyle = '#fde047';
        ctx.font = 'bold 14px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillText('ACOUSTIC TUMBLER', 14, 26);
        ctx.textAlign = 'right';
        ctx.fillText(`POS ${String(d.safePos).padStart(2, '0')}`, 306, 26);

        // Live seismic waveform that intensifies near the target tumbler
        const prox = d.safeProximity;
        ctx.strokeStyle = prox > 0.7 ? '#4ade80' : '#facc15';
        ctx.lineWidth = 2.5;
        ctx.beginPath();
        for (let x = 14; x <= 306; x += 4) {
          const env = Math.exp(-Math.pow((x - 160) / 55, 2));
          const wave = Math.sin(x * 0.22 + t * 0.025) * (6 + prox * 58 * env)
                     + Math.sin(x * 0.61 - t * 0.04) * (3 + prox * 16 * env);
          const y = 122 + wave;
          if (x === 14) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.stroke();

        // Subtle lock-in progress bar while holding on target
        ctx.strokeStyle = '#475569';
        ctx.strokeRect(24, 198, 272, 16);
        if (d.safeHoldProgress > 0) {
          ctx.fillStyle = '#4ade80';
          ctx.fillRect(26, 200, Math.round(268 * d.safeHoldProgress), 12);
        }
        // 3 tumbler lock pips
        for (let k = 0; k < 3; k++) {
          ctx.fillStyle = k < d.safeTumblersLocked ? '#4ade80' : '#334155';
          ctx.beginPath();
          ctx.arc(136 + k * 24, 48, 5, 0, Math.PI * 2);
          ctx.fill();
        }

      } else if (d.stage === Stage.MORSE) {
        // STAGE 4: RF Carrier Spectrum + Live Scrolling TX Waveform
        txHistory.push(d.morseTxDown ? 1 : 0);
        if (txHistory.length > 80) txHistory.shift();

        drawGrid('rgba(249, 115, 22, 0.14)');
        ctx.fillStyle = '#fb923c';
        ctx.font = 'bold 15px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillText(`RF ${d.morseFreq} MHz`, 14, 28);
        ctx.textAlign = 'right';
        ctx.fillStyle = d.morseBeaconOn ? '#fde047' : '#64748b';
        ctx.fillText(d.morseBeaconOn ? 'RX ●' : 'RX ○', 306, 28);

        // Scrolling TX square-wave trace
        ctx.strokeStyle = '#38bdf8';
        ctx.lineWidth = 3;
        ctx.beginPath();
        for (let i = 0; i < txHistory.length; i++) {
          const x = 16 + (i / (txHistory.length - 1)) * 288;
          const y = txHistory[i] ? 86 : 154;
          if (i === 0) ctx.moveTo(x, y);
          else {
            const prevY = txHistory[i - 1] ? 86 : 154;
            if (prevY !== y) ctx.lineTo(x, prevY);
            ctx.lineTo(x, y);
          }
        }
        ctx.stroke();

        // Raw dot/dash buffer echo at bottom
        ctx.fillStyle = '#e2e8f0';
        ctx.font = 'bold 18px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText(`TX: ${d.morseBuffer || '...'}`, 160, 212);

      } else if (d.stage === Stage.KEYPAD) {
        // STAGE 5: Final Override Auth Terminal
        drawGrid('rgba(56, 189, 248, 0.12)');
        ctx.fillStyle = '#38bdf8';
        ctx.font = 'bold 16px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('FINAL OVERRIDE', 160, 48);
        ctx.font = '13px Menlo, monospace';
        ctx.fillStyle = '#94a3b8';
        ctx.fillText('AUTH CODE REQUIRED', 160, 74);

        // 4-slot entry box
        const code = d.keypadEntry.padEnd(4, '_');
        ctx.strokeStyle = '#38bdf8';
        ctx.lineWidth = 2;
        ctx.strokeRect(48, 102, 224, 54);
        ctx.fillStyle = '#f8fafc';
        ctx.font = 'bold 34px Menlo, monospace';
        ctx.fillText(code.split('').join(' '), 160, 141);

        ctx.font = '13px Menlo, monospace';
        ctx.fillStyle = '#64748b';
        ctx.fillText('[*] CLEAR   [#] EXEC', 160, 206);
      }

      // Fault flash overlay (diegetic CRT error bar on any strike)
      if (d.faultFlashMs > 0) {
        ctx.strokeStyle = '#ef4444';
        ctx.lineWidth = 6;
        ctx.strokeRect(3, 3, 314, 234);
        ctx.fillStyle = 'rgba(185, 28, 28, 0.90)';
        ctx.fillRect(14, 98, 292, 44);
        ctx.fillStyle = '#ffffff';
        ctx.font = 'bold 16px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText(d.faultText || 'SYSTEM FAULT', 160, 126);
      }

      drawScanlines();
    }

    return { render };
  }

  BombSim.drawSimonGlyphCanvas = drawSimonGlyphCanvas;
  BombSim.simonGlyphSvg = simonGlyphSvg;
  BombSim.createCoreS3Renderer = createCoreS3Renderer;
})(window);
