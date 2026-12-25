// ============================================================================
// sim/platform/cores3_canvas.js — Diegetic 320x240 CoreS3 CRT Renderer
// Mirrors M5GFX / LGFX_Sprite vector drawing primitives on CoreS3 IPS display:
//   Stage 1 (PATCH):  Live Multimeter Scope (AWAITING PROBE -> 4 waveforms!)
//   Stage 2 (SIMON):  Steady cyan schematic glyph + PHASE NORMAL/INVERTED
//   Stage 3 (SAFE):   Bold capitalized homophone word (NO POS HUD!)
//   Stage 4 (MORSE):  3x3 Word Grid (dots on TUTORIAL, 2-letter on NORMAL, word on HARD)
//   Stage 5 (KEYPAD): KTaNE Memory (big top digit 1..4 + 4 shuffled key boxes)
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function drawSimonGlyphCanvas(ctx, glyphId, cx, cy, r) {
    ctx.save();
    ctx.translate(cx, cy);
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    ctx.lineWidth = 4;

    switch (glyphId) {
      case 0: // RETICLE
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
      case 1: // PRISM
        ctx.beginPath();
        ctx.moveTo(0, -r * 0.65); ctx.lineTo(r * 0.85, r * 0.78); ctx.lineTo(-r * 0.85, r * 0.78); ctx.closePath();
        ctx.moveTo(0, -r * 0.65); ctx.lineTo(0, r * 0.78);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(0, -r * 0.92, r * 0.12, 0, Math.PI * 2);
        ctx.fill();
        break;
      case 2: // TRIDENT
        ctx.beginPath();
        ctx.moveTo(-r * 0.65, -r * 0.75); ctx.lineTo(-r * 0.65, r * 0.05); ctx.lineTo(r * 0.65, r * 0.05); ctx.lineTo(r * 0.65, -r * 0.75);
        ctx.moveTo(0, -r * 0.90); ctx.lineTo(0, r * 0.80);
        ctx.moveTo(-r * 0.55, r * 0.52); ctx.lineTo(r * 0.55, r * 0.52);
        ctx.stroke();
        break;
      case 3: // HOURGLASS
        ctx.beginPath();
        ctx.moveTo(-r * 0.75, -r * 0.78); ctx.lineTo(r * 0.75, -r * 0.78);
        ctx.lineTo(-r * 0.75, r * 0.78); ctx.lineTo(r * 0.75, r * 0.78); ctx.closePath();
        ctx.moveTo(-r * 0.92, 0); ctx.lineTo(-r * 0.45, 0);
        ctx.moveTo(r * 0.45, 0); ctx.lineTo(r * 0.92, 0);
        ctx.stroke();
        break;
      case 4: // COIL
        ctx.beginPath();
        ctx.moveTo(0, -r * 0.88); ctx.lineTo(r * 0.88, 0); ctx.lineTo(0, r * 0.88); ctx.lineTo(-r * 0.88, 0); ctx.closePath();
        ctx.moveTo(-r * 0.58, 0); ctx.lineTo(-r * 0.30, -r * 0.28); ctx.lineTo(0, r * 0.28);
        ctx.lineTo(r * 0.30, -r * 0.28); ctx.lineTo(r * 0.58, 0);
        ctx.stroke();
        break;
      case 5: // ORBIT
        ctx.beginPath();
        ctx.arc(0, 0, r * 0.68, 0, Math.PI * 2);
        ctx.moveTo(-r * 0.88, r * 0.88); ctx.lineTo(r * 0.88, -r * 0.88);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(-r * 0.72, -r * 0.72, r * 0.14, 0, Math.PI * 2);
        ctx.arc(r * 0.72, r * 0.72, r * 0.14, 0, Math.PI * 2);
        ctx.fill();
        break;
      case 6: // ANVIL
        ctx.beginPath();
        ctx.moveTo(-r * 0.80, -r * 0.55); ctx.lineTo(r * 0.80, -r * 0.55);
        ctx.lineTo(r * 0.42, r * 0.15); ctx.lineTo(-r * 0.42, r * 0.15); ctx.closePath();
        ctx.rect(-r * 0.35, r * 0.15, r * 0.70, r * 0.42);
        ctx.moveTo(-r * 0.68, r * 0.76); ctx.lineTo(r * 0.68, r * 0.76);
        ctx.stroke();
        ctx.beginPath(); ctx.arc(0, -r * 0.82, r * 0.11, 0, Math.PI * 2); ctx.fill();
        break;
      case 7: // RADAR
        ctx.beginPath();
        ctx.arc(0, r * 0.55, r * 0.86, Math.PI, 0);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(0, r * 0.55, r * 0.48, Math.PI, 0);
        ctx.moveTo(-r * 0.88, r * 0.55); ctx.lineTo(r * 0.88, r * 0.55);
        ctx.moveTo(0, r * 0.55); ctx.lineTo(r * 0.56, -r * 0.58);
        ctx.stroke();
        ctx.beginPath(); ctx.arc(0, r * 0.55, r * 0.12, 0, Math.PI * 2); ctx.fill();
        break;
      case 8: // SHIELD
        ctx.beginPath();
        ctx.moveTo(-r * 0.68, -r * 0.72); ctx.lineTo(r * 0.68, -r * 0.72);
        ctx.lineTo(r * 0.68, 0); ctx.lineTo(0, r * 0.84); ctx.lineTo(-r * 0.68, 0); ctx.closePath();
        ctx.moveTo(0, -r * 0.72); ctx.lineTo(0, r * 0.84);
        ctx.moveTo(-r * 0.68, -r * 0.14); ctx.lineTo(r * 0.68, -r * 0.14);
        ctx.stroke();
        break;
      case 9: // CROWN
        ctx.beginPath();
        ctx.moveTo(-r * 0.76, r * 0.42); ctx.lineTo(-r * 0.76, -r * 0.48);
        ctx.lineTo(-r * 0.34, 0); ctx.lineTo(0, -r * 0.64);
        ctx.lineTo(r * 0.34, 0); ctx.lineTo(r * 0.76, -r * 0.48);
        ctx.lineTo(r * 0.76, r * 0.42); ctx.closePath();
        ctx.moveTo(-r * 0.76, r * 0.74); ctx.lineTo(r * 0.76, r * 0.74);
        ctx.stroke();
        break;
      case 10: // ANCHOR
        ctx.beginPath();
        ctx.arc(0, -r * 0.66, r * 0.18, 0, Math.PI * 2);
        ctx.moveTo(0, -r * 0.48); ctx.lineTo(0, r * 0.76);
        ctx.moveTo(-r * 0.50, -r * 0.20); ctx.lineTo(r * 0.50, -r * 0.20);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(0, r * 0.18, r * 0.66, 0.12 * Math.PI, 0.88 * Math.PI);
        ctx.stroke();
        break;
      case 11: // EYE
        ctx.beginPath();
        ctx.moveTo(-r * 0.88, 0);
        ctx.quadraticCurveTo(0, -r * 0.76, r * 0.88, 0);
        ctx.quadraticCurveTo(0, r * 0.76, -r * 0.88, 0);
        ctx.stroke();
        ctx.beginPath(); ctx.arc(0, 0, r * 0.34, 0, Math.PI * 2); ctx.stroke();
        ctx.beginPath(); ctx.arc(0, 0, r * 0.12, 0, Math.PI * 2); ctx.fill();
        break;
      case 12: // KEYHOLE
        ctx.beginPath();
        ctx.rect(-r * 0.76, -r * 0.84, r * 1.52, r * 1.68);
        ctx.stroke();
        ctx.beginPath(); ctx.arc(0, -r * 0.24, r * 0.28, 0, Math.PI * 2); ctx.stroke();
        ctx.beginPath();
        ctx.moveTo(-r * 0.18, 0); ctx.lineTo(r * 0.18, 0);
        ctx.lineTo(r * 0.28, r * 0.56); ctx.lineTo(-r * 0.28, r * 0.56); ctx.closePath();
        ctx.stroke();
        break;
      case 13: // BOLT
        ctx.beginPath();
        ctx.moveTo(r * 0.22, -r * 0.84); ctx.lineTo(-r * 0.48, r * 0.08);
        ctx.lineTo(r * 0.08, r * 0.08); ctx.lineTo(-r * 0.22, r * 0.84);
        ctx.stroke();
        ctx.beginPath();
        ctx.arc(-r * 0.62, -r * 0.48, r * 0.12, 0, Math.PI * 2);
        ctx.arc(r * 0.62, r * 0.48, r * 0.12, 0, Math.PI * 2);
        ctx.fill();
        break;
      case 14: // COMPASS
        ctx.beginPath();
        ctx.moveTo(0, -r * 0.90); ctx.lineTo(r * 0.24, -r * 0.24);
        ctx.lineTo(r * 0.90, 0); ctx.lineTo(r * 0.24, r * 0.24);
        ctx.lineTo(0, r * 0.90); ctx.lineTo(-r * 0.24, r * 0.24);
        ctx.lineTo(-r * 0.90, 0); ctx.lineTo(-r * 0.24, -r * 0.24); ctx.closePath();
        ctx.stroke();
        ctx.beginPath(); ctx.arc(0, 0, r * 0.14, 0, Math.PI * 2); ctx.fill();
        break;
      case 15: // TUNING
      default:
        ctx.beginPath();
        ctx.moveTo(-r * 0.34, -r * 0.78); ctx.lineTo(-r * 0.34, -r * 0.06);
        ctx.arc(0, -r * 0.06, r * 0.34, Math.PI, 0, true);
        ctx.lineTo(r * 0.34, -r * 0.78);
        ctx.moveTo(0, r * 0.28); ctx.lineTo(0, r * 0.84);
        ctx.moveTo(-r * 0.34, r * 0.84); ctx.lineTo(r * 0.34, r * 0.84);
        ctx.stroke();
        ctx.beginPath();
        ctx.moveTo(-r * 0.68, -r * 0.62); ctx.quadraticCurveTo(-r * 0.84, -r * 0.34, -r * 0.68, -r * 0.06);
        ctx.moveTo(r * 0.68, -r * 0.62); ctx.quadraticCurveTo(r * 0.84, -r * 0.34, r * 0.68, -r * 0.06);
        ctx.stroke();
        break;
    }
    ctx.restore();
  }

  function simonGlyphSvg(glyphId) {
    const shapes = [
      `<circle cx="32" cy="32" r="20"/><line x1="6" y1="32" x2="23" y2="32"/><line x1="41" y1="32" x2="58" y2="32"/><line x1="32" y1="6" x2="32" y2="23"/><line x1="32" y1="41" x2="32" y2="58"/><circle cx="32" cy="32" r="3.5" fill="currentColor"/>`,
      `<polygon points="32,15 54,52 10,52"/><line x1="32" y1="15" x2="32" y2="52"/><circle cx="32" cy="8" r="3.2" fill="currentColor"/>`,
      `<polyline points="15,12 15,34 49,34 49,12"/><line x1="32" y1="8" x2="32" y2="54"/><line x1="18" y1="46" x2="46" y2="46"/>`,
      `<polygon points="12,12 52,12 12,52 52,52"/><line x1="6" y1="32" x2="20" y2="32"/><line x1="44" y1="32" x2="58" y2="32"/>`,
      `<polygon points="32,8 56,32 32,56 8,32"/><polyline points="16,32 24,24 32,40 40,24 48,32"/>`,
      `<circle cx="32" cy="32" r="18"/><line x1="9" y1="55" x2="55" y2="9"/><circle cx="13" cy="13" r="3.5" fill="currentColor"/><circle cx="51" cy="51" r="3.5" fill="currentColor"/>`,
      `<polygon points="8,16 56,16 44,36 20,36"/><rect x="22" y="36" width="20" height="12"/><line x1="12" y1="54" x2="52" y2="54"/><circle cx="32" cy="8" r="3" fill="currentColor"/>`,
      `<path d="M12,48 A28,28 0 0,1 52,48"/><path d="M21,48 A17,17 0 0,1 43,48"/><line x1="8" y1="48" x2="56" y2="48"/><line x1="32" y1="48" x2="48" y2="16"/><circle cx="32" cy="48" r="3.5" fill="currentColor"/>`,
      `<polygon points="12,12 52,12 52,32 32,56 12,32"/><line x1="32" y1="12" x2="32" y2="56"/><line x1="12" y1="28" x2="52" y2="28"/>`,
      `<polygon points="10,44 10,18 22,32 32,14 42,32 54,18 54,44"/><line x1="10" y1="53" x2="54" y2="53"/>`,
      `<circle cx="32" cy="13" r="5"/><line x1="32" y1="18" x2="32" y2="54"/><line x1="18" y1="26" x2="46" y2="26"/><path d="M12,38 A20,18 0 0,0 52,38"/>`,
      `<path d="M6,32 Q32,10 58,32 Q32,54 6,32 Z"/><circle cx="32" cy="32" r="10"/><circle cx="32" cy="32" r="3.5" fill="currentColor"/>`,
      `<rect x="10" y="8" width="44" height="48" rx="6"/><circle cx="32" cy="25" r="8"/><polygon points="27,32 37,32 40,48 24,48"/>`,
      `<polyline points="38,8 18,34 34,34 26,56"/><circle cx="14" cy="18" r="3.5" fill="currentColor"/><circle cx="50" cy="46" r="3.5" fill="currentColor"/>`,
      `<polygon points="32,6 39,25 58,32 39,39 32,58 25,39 6,32 25,25"/><circle cx="32" cy="32" r="4" fill="currentColor"/>`,
      `<path d="M22,10 L22,30 A10,10 0 0,0 42,30 L42,10"/><line x1="32" y1="40" x2="32" y2="56"/><line x1="22" y1="56" x2="42" y2="56"/><path d="M12,14 Q8,22 12,30"/><path d="M52,14 Q56,22 52,30"/>`,
    ];
    return `<svg class="glyph-svg" viewBox="0 0 64 64" width="34" height="34" fill="none" stroke="currentColor" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round">${shapes[glyphId] || ''}</svg>`;
  }

  function createCoreS3Renderer(canvas) {
    canvas.width = 320;
    canvas.height = 240;
    const ctx = canvas.getContext('2d');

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
      for (let y = 0; y < 240; y += 3) ctx.fillRect(0, y, 320, 1);
    }

    function drawGlitch(t) {
      ctx.fillStyle = '#05080d';
      ctx.fillRect(0, 0, 320, 240);
      for (let i = 0; i < 22; i++) {
        const y = (i * 37 + Math.floor(t * 0.4)) % 240;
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

      if (d.phase === Phase.ARMED_CLOSED) {
        ctx.fillStyle = '#030508';
        ctx.fillRect(0, 0, 320, 240);
        return;
      }

      if (d.phase === Phase.BOOT_FAULT) {
        const pulse = Math.floor(t / 350) % 2 === 0;
        ctx.fillStyle = pulse ? '#240905' : '#140402';
        ctx.fillRect(0, 0, 320, 240);
        drawGrid('rgba(245, 158, 11, 0.16)');
        ctx.strokeStyle = pulse ? '#f59e0b' : '#dc2626';
        ctx.lineWidth = 4;
        ctx.strokeRect(12, 12, 296, 216);
        ctx.textAlign = 'center';
        ctx.fillStyle = '#f87171';
        ctx.font = 'bold 26px Menlo, monospace';
        ctx.fillText('FAULT:', 160, 88);
        ctx.fillStyle = '#fef2f2';
        ctx.font = 'bold 18px Menlo, monospace';
        ctx.fillText('Remove patchbay wires', 160, 128);
        ctx.fillStyle = '#fbbf24';
        ctx.font = '12px Menlo, monospace';
        ctx.fillText('CLEAR TX / RX BUS TO ARM', 160, 174);
        drawScanlines();
        return;
      }

      if (d.transitionMs > 0) {
        drawGlitch(t);
        drawScanlines();
        return;
      }

      ctx.fillStyle = '#040b0e';
      ctx.fillRect(0, 0, 320, 240);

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

      // ====================================================================
      // STAGE 1: PATCHBAY — Live Multimeter Oscilloscope
      // ====================================================================
      if (d.stage === Stage.PATCH) {
        drawGrid('rgba(34, 197, 94, 0.13)');
        const rid = d.patchReadingId; // -1 awaiting, 0=48V SPIKE, 1=FLATLINE, 2=SQUARE SYNC, 3=PHASE DRIFT
        const waveCol = rid === 0 ? '#f59e0b' : rid === 1 ? '#94a3b8' : rid === 2 ? '#38bdf8' : rid === 3 ? '#c084fc' : '#22c55e';

        ctx.fillStyle = waveCol;
        ctx.font = 'bold 17px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillText(d.patchReadingCode, 14, 28);

        ctx.textAlign = 'right';
        ctx.fillStyle = '#64748b';
        ctx.font = '12px Menlo, monospace';
        ctx.fillText(d.patchProbed ? (d.patchProbePulled ? 'PROBE: PULLED' : 'PROBE: LIVE') : 'TX / RX', 306, 28);

        ctx.strokeStyle = waveCol;
        ctx.lineWidth = 3;
        ctx.shadowColor = waveCol;
        ctx.shadowBlur = 8;
        ctx.beginPath();
        for (let x = 14; x <= 306; x += 3) {
          let y = 128;
          if (rid === -1) {
            // Subtle idle standby hum
            y = 128 + Math.sin(x * 0.04 + t * 0.004) * 10 + Math.sin(x * 0.19) * 2;
          } else if (rid === 0) {
            // 48V SPIKE: Tall sharp amber peaks!
            const s = Math.sin(x * 0.065 + t * 0.009);
            y = 128 - Math.sign(s) * Math.pow(Math.abs(s), 0.55) * 60;
          } else if (rid === 1) {
            // FLATLINE: Dead 0V line with tiny noise
            y = 128 + (Math.sin(x * 0.7 + t * 0.02) * 1.2);
          } else if (rid === 2) {
            // SQUARE SYNC: Clean digital clock square wave!
            y = 128 + (Math.sin(x * 0.07 + t * 0.007) >= 0 ? -42 : 42);
          } else {
            // PHASE DRIFT: Overlapping jittery beat wave
            y = 128 + Math.sin(x * 0.05 + t * 0.008) * 32 + Math.sin(x * 0.14 - t * 0.015) * 22;
          }
          if (x === 14) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.stroke();
        ctx.shadowBlur = 0;

      // ====================================================================
      // STAGE 2: SIMON — Steady Cyan Schematic Glyph + Phase Relay Indicator
      // ====================================================================
      } else if (d.stage === Stage.SIMON) {
        drawGrid('rgba(56, 189, 248, 0.13)');
        const col = '#38bdf8';
        ctx.strokeStyle = col;
        ctx.fillStyle = col;
        ctx.shadowColor = col;
        ctx.shadowBlur = 12;
        drawSimonGlyphCanvas(ctx, d.simonGlyphId, 160, 108, 60);
        ctx.shadowBlur = 0;

        // Clear real-world 3-phase status bar at bottom
        ctx.fillStyle = 'rgba(2, 8, 16, 0.82)';
        ctx.fillRect(14, 192, 292, 34);
        ctx.font = 'bold 14px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillStyle = d.simonPhaseInverted ? '#f59e0b' : '#4ade80';
        ctx.fillText(`PHASE: ${d.simonPhaseInverted ? 'INVERTED' : 'NORMAL'}`, 24, 214);

        // Round progress dots on right
        for (let i = 0; i < d.simonMaxRound; i++) {
          ctx.fillStyle = i < (d.simonRound - 1) ? '#4ade80' : (i === d.simonRound - 1 ? '#38bdf8' : '#334155');
          ctx.beginPath();
          ctx.arc(286 - (d.simonMaxRound - 1 - i) * 16, 209, 4.5, 0, Math.PI * 2);
          ctx.fill();
        }

      // ====================================================================
      // STAGE 3: SAFE CRACKER — Bold Capitalized Homophone Word (NO POS HUD!)
      // ====================================================================
      } else if (d.stage === Stage.SAFE) {
        drawGrid('rgba(250, 204, 21, 0.11)');
        ctx.strokeStyle = 'rgba(250, 204, 21, 0.45)';
        ctx.lineWidth = 2;
        ctx.strokeRect(18, 22, 284, 196);

        // Big bold word centered — Defuser reads it aloud to Expert!
        ctx.fillStyle = '#fde047';
        ctx.font = 'bold 54px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.shadowColor = 'rgba(250, 204, 21, 0.55)';
        ctx.shadowBlur = 10;
        ctx.fillText(d.safeWord || '---', 160, 134);
        ctx.shadowBlur = 0;

        // Tumbler step pips at top
        for (let k = 0; k < d.safeTotalSteps; k++) {
          ctx.fillStyle = k < d.safeStep ? '#4ade80' : (k === d.safeStep ? '#fde047' : '#334155');
          ctx.beginPath();
          ctx.arc(160 + (k - (d.safeTotalSteps - 1) / 2) * 28, 48, 5.5, 0, Math.PI * 2);
          ctx.fill();
        }

        // Subtle bottom lock-in bar ONLY while actively holding the correct target
        if (d.safeHoldProgress > 0) {
          ctx.fillStyle = '#4ade80';
          ctx.fillRect(36, 194, Math.round(248 * d.safeHoldProgress), 10);
        }

      // ====================================================================
      // STAGE 4: MORSE — Full-Screen 3x3 Word Grid (Zero beacon / TX echo!)
      // ====================================================================
      } else if (d.stage === Stage.MORSE) {
        ctx.fillStyle = '#040910';
        ctx.fillRect(0, 0, 320, 240);

        const padX = 10, padY = 10, gap = 7;
        const cellW = (320 - padX * 2 - gap * 2) / 3;
        const cellH = (240 - padY * 2 - gap * 2) / 3;

        for (let idx = 0; idx < 9; idx++) {
          const item = d.morseGrid[idx];
          if (!item) continue;
          const r = Math.floor(idx / 3);
          const c = idx % 3;
          const x = padX + c * (cellW + gap);
          const y = padY + r * (cellH + gap);

          ctx.fillStyle = '#0d1724';
          ctx.strokeStyle = '#334155';
          ctx.lineWidth = 1.8;
          ctx.fillRect(x, y, cellW, cellH);
          ctx.strokeRect(x, y, cellW, cellH);

          ctx.textAlign = 'center';
          ctx.fillStyle = '#f8fafc';
          ctx.font = 'bold 22px Menlo, monospace';
          const wordY = (d.morseShowRawDots || d.morseShowReplyCode) ? (y + 31) : (y + 44);
          ctx.fillText(item.word, x + cellW / 2, wordY);

          if (d.morseShowRawDots) {
            // TUTORIAL mode: show raw dots & dashes directly in the grid cell!
            const pretty = item.pattern.replace(/\./g, '·').replace(/-/g, '−');
            ctx.fillStyle = '#38bdf8';
            ctx.font = 'bold 16px Menlo, monospace';
            ctx.fillText(pretty, x + cellW / 2, y + 57);
          } else if (d.morseShowReplyCode) {
            // NORMAL mode: show 2-letter reply code in cell
            ctx.fillStyle = '#fb923c';
            ctx.font = 'bold 15px Menlo, monospace';
            ctx.fillText(item.reply, x + cellW / 2, y + 57);
          }
        }

      // ====================================================================
      // STAGE 4: LABYRINTH — 9-Hole Tilt Maze (ball driven by whole-box IMU tilt)
      // Target hole is NEVER shown on-screen (Expert manual rule only!)
      // ====================================================================
      } else if (d.stage === Stage.LABYRINTH) {
        drawGrid('rgba(74, 222, 128, 0.10)');
        const lab = BombSim.LABYRINTH;
        const board = lab.BOARDS[Math.max(0, Math.min(3, d.labBoardId || 0))];

        // Header (no target leak — course letter only)
        ctx.textAlign = 'left';
        ctx.fillStyle = '#94a3b8';
        ctx.font = 'bold 13px Menlo, monospace';
        ctx.fillText(`COURSE ${board.code} // GRAVITY CONDUIT`, 14, 26);
        ctx.textAlign = 'right';
        ctx.fillStyle = '#4ade80';
        ctx.fillText('HOLD LEVEL & TILT GENTLY', 306, 26);

        // Playfield + walls
        ctx.fillStyle = '#06110c';
        ctx.fillRect(lab.FIELD.x, lab.FIELD.y, lab.FIELD.w, lab.FIELD.h);
        ctx.strokeStyle = '#334155';
        ctx.lineWidth = 2;
        ctx.strokeRect(lab.FIELD.x, lab.FIELD.y, lab.FIELD.w, lab.FIELD.h);

        ctx.fillStyle = '#3f4a58';
        ctx.strokeStyle = '#64748b';
        ctx.lineWidth = 1;
        for (const [wx, wy, ww, wh] of board.walls) {
          ctx.fillRect(wx, wy, ww, wh);
          ctx.strokeRect(wx, wy, ww, wh);
        }

        // Holes: dark wells with number chips (recessed look)
        lab.HOLES.forEach((h, i) => {
          const sinking = d.labDropHoleIdx === i;
          ctx.beginPath();
          ctx.arc(h.x, h.y, lab.HOLE_R, 0, Math.PI * 2);
          ctx.fillStyle = sinking ? '#102a18' : '#0a0d12';
          ctx.fill();
          if (d.labSolved && sinking) {
            ctx.strokeStyle = '#4ade80';
            ctx.lineWidth = 3;
          } else {
            ctx.strokeStyle = '#526171';
            ctx.lineWidth = 1.5;
          }
          ctx.stroke();
          ctx.fillStyle = '#9db4cd';
          ctx.font = 'bold 9px Menlo, monospace';
          ctx.textAlign = 'center';
          ctx.fillText(String(h.n), h.x, h.y - lab.HOLE_R - 3);
        });

        // Ball (silver ball bearing) — shrinks while sinking
        if (!d.labSolved || d.labDropHoleIdx < 0) {
          let bx = d.labBallX, by = d.labBallY, br = lab.BALL_R;
          if (d.labDropHoleIdx >= 0) {
            const hole = lab.HOLES[d.labDropHoleIdx];
            const p = Math.min(1, d.labDropMs / lab.DROP_ANIM_MS);
            bx = bx + (hole.x - bx) * p;
            by = by + (hole.y - by) * p;
            br = lab.BALL_R * (1 - p * 0.85);
          }
          const grad = ctx.createRadialGradient(bx - br * 0.35, by - br * 0.35, br * 0.15, bx, by, br);
          grad.addColorStop(0, '#f1f5f9');
          grad.addColorStop(0.6, '#94a3b8');
          grad.addColorStop(1, '#475569');
          ctx.beginPath();
          ctx.arc(bx, by, Math.max(1.2, br), 0, Math.PI * 2);
          ctx.fillStyle = grad;
          ctx.fill();
        }

        // Wrong-hole strike flash
        if (d.labResetFlashMs > 0 && Math.floor(d.elapsedMs / 120) % 2 === 0) {
          ctx.fillStyle = 'rgba(239, 68, 68, 0.22)';
          ctx.fillRect(lab.FIELD.x, lab.FIELD.y, lab.FIELD.w, lab.FIELD.h);
        }

        // Start pocket marker
        ctx.strokeStyle = 'rgba(148, 163, 184, 0.5)';
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.arc(lab.BALL_START.x, lab.BALL_START.y, lab.BALL_R + 3, 0, Math.PI * 2);
        ctx.stroke();
        ctx.fillStyle = 'rgba(148, 163, 184, 0.9)';
        ctx.font = 'bold 9px Menlo, monospace';
        ctx.textAlign = 'right';
        ctx.fillText('START', lab.BALL_START.x + 2, lab.BALL_START.y + 16);

      // ====================================================================
      // STAGE 6: SLIDERS — 3 Ping-Pong Tracks (tap to brake in target zone)
      // Target zones are NEVER outlined on-screen (3-digit code from Expert!)
      // ====================================================================
      } else if (d.stage === Stage.SLIDERS) {
        drawGrid('rgba(56, 189, 248, 0.10)');
        const sl = BombSim.SLIDERS;
        const tracks = d.sliderTracks && d.sliderTracks.length === 3
          ? d.sliderTracks
          : [{ posNorm: 0.5 }, { posNorm: 0.5 }, { posNorm: 0.5 }];

        ctx.textAlign = 'left';
        ctx.fillStyle = '#94a3b8';
        ctx.font = 'bold 13px Menlo, monospace';
        ctx.fillText('BRAKE INTERLOCK', 14, 26);
        ctx.textAlign = 'right';
        ctx.fillStyle = '#38bdf8';
        ctx.fillText('TAP TRACK AT TARGET ZONE', 306, 26);

        const zoneH = (sl.BOT_Y - sl.TOP_Y) / sl.ZONES;
        tracks.forEach((tr, i) => {
          const rect = BombSim.sliderTrackRect(i);
          const locked = !!tr.locked;
          const bad = tr.flashMs > 0 && tr.flashType === 2;
          const good = tr.flashMs > 0 && tr.flashType === 1;

          // Track column
          ctx.fillStyle = locked ? '#0a1f12' : (bad ? '#240808' : '#0a1220');
          ctx.fillRect(rect.x, rect.y, rect.w, rect.h);
          ctx.strokeStyle = locked ? '#4ade80' : (bad ? '#ef4444' : '#334155');
          ctx.lineWidth = locked ? 3 : 2;
          ctx.strokeRect(rect.x, rect.y, rect.w, rect.h);

          // Zone tick lines + number chips 1..5 (targets NOT highlighted!)
          ctx.font = 'bold 11px Menlo, monospace';
          for (let z = 1; z <= sl.ZONES; z++) {
            const zy = sl.TOP_Y + z * zoneH;
            if (z < sl.ZONES) {
              ctx.strokeStyle = 'rgba(100, 116, 139, 0.55)';
              ctx.lineWidth = 1;
              ctx.beginPath();
              ctx.moveTo(rect.x + 4, zy);
              ctx.lineTo(rect.x + rect.w - 4, zy);
              ctx.stroke();
            }
            ctx.fillStyle = '#94a3b8';
            ctx.textAlign = 'center';
            ctx.fillText(String(z), rect.x + rect.w / 2, zy - zoneH + 15);
          }

          // Ping-pong marker
          const my = BombSim.sliderMarkerY(i, tr.posNorm || 0.5);
          const mCol = locked ? '#4ade80' : (bad ? '#ef4444' : '#38bdf8');
          ctx.fillStyle = mCol;
          ctx.shadowColor = mCol;
          ctx.shadowBlur = 8;
          ctx.fillRect(rect.x + 6, my - 5, rect.w - 12, 10);
          ctx.shadowBlur = 0;

          // Track letter above
          ctx.fillStyle = locked ? '#4ade80' : '#cbd5e1';
          ctx.font = 'bold 15px Menlo, monospace';
          ctx.textAlign = 'center';
          ctx.fillText(String.fromCharCode(65 + i), rect.x + rect.w / 2, rect.y - 8);

          // Good flash ring after lock
          if (good) {
            ctx.strokeStyle = '#4ade80';
            ctx.lineWidth = 2;
            ctx.strokeRect(rect.x + 3, rect.y + 3, rect.w - 6, rect.h - 6);
          }
        });

        // Lock progress dots
        ctx.textAlign = 'center';
        ctx.font = 'bold 12px Menlo, monospace';
        ctx.fillStyle = '#64748b';
        ctx.fillText(tracks.filter(t => t.locked).length + ' / 3 LOCKED', 160, 236);

      // ====================================================================
      // STAGE 7: KEYPAD — Stroop Override Test (Color Word in Clashing Ink + 4 Colored Key Slots)
      // ====================================================================
      } else if (d.stage === Stage.KEYPAD) {
        drawGrid('rgba(148, 163, 184, 0.10)');
        const palette = BombSim.STROOP_COLORS;
        const inkHex = (palette[d.stroopInkId] || palette[0]).hex;

        // Round progress dots on right edge
        for (let r = 0; r < d.stroopTotalRounds; r++) {
          ctx.fillStyle = r < d.stroopRound ? '#4ade80' : (r === d.stroopRound ? '#f8fafc' : '#334155');
          ctx.beginPath();
          ctx.arc(302, 34 + r * 22, 5.5, 0, Math.PI * 2);
          ctx.fill();
        }

        // Top Stroop Word panel (color word painted in clashing ink!)
        ctx.fillStyle = '#070c14';
        ctx.strokeStyle = '#475569';
        ctx.lineWidth = 2;
        ctx.fillRect(18, 20, 266, 102);
        ctx.strokeRect(18, 20, 266, 102);

        ctx.fillStyle = inkHex;
        ctx.shadowColor = inkHex;
        ctx.shadowBlur = 10;
        ctx.font = 'bold 50px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText(d.stroopWord || '---', 151, 90);
        ctx.shadowBlur = 0;

        // 4 Vividly Color-Tinted Keypad Key Boxes along bottom (Slots 1, 2, 3, 4)
        const boxW = 60, boxH = 72, startX = 18, gap = 9;
        for (let i = 0; i < 4; i++) {
          const b = d.stroopBoxes[i] || { key: '?', colorId: 0 };
          const bHex = (palette[b.colorId] || palette[0]).hex;
          const bx = startX + i * (boxW + gap);
          const by = 142;

          ctx.fillStyle = '#0c121d';
          ctx.strokeStyle = bHex;
          ctx.lineWidth = 4;
          ctx.fillRect(bx, by, boxW, boxH);
          ctx.strokeRect(bx, by, boxW, boxH);

          // Colored top header bar on each box so box color is unmistakable!
          ctx.fillStyle = bHex;
          ctx.fillRect(bx, by, boxW, 12);

          ctx.fillStyle = '#f8fafc';
          ctx.font = 'bold 34px Menlo, monospace';
          ctx.fillText(b.key, bx + boxW / 2, by + 54);
        }

      // --- OPTIONAL STAGE: SHORTWAVE NUMBERS STATION TUNER ---
      } else if (d.stage === Stage.VOICE_PIN) {
        drawGrid('rgba(56, 189, 248, 0.14)');

        // Top Shortwave Receiver Panel
        ctx.fillStyle = '#070c14';
        ctx.strokeStyle = d.voiceLocked ? '#4ade80' : '#38bdf8';
        ctx.lineWidth = 2;
        ctx.fillRect(14, 12, 292, 100);
        ctx.strokeRect(14, 12, 292, 100);

        const mhz = (4.10 + (d.voiceTunedChan || 0) * 0.20).toFixed(2);
        ctx.fillStyle = d.voiceLocked ? '#4ade80' : '#fde047';
        ctx.font = 'bold 20px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillText(`${mhz} MHz`, 24, 35);

        ctx.fillStyle = d.voiceLocked ? '#4ade80' : '#f59e0b';
        ctx.font = 'bold 12px Menlo, monospace';
        ctx.textAlign = 'right';
        ctx.fillText(d.voiceLocked ? 'CARRIER LOCK' : 'TUNE DIAL', 296, 33);

        // S-Meter Signal Strength Bar (10 segments)
        const sig = d.voiceSignal || 0;
        const segs = Math.round(sig * 10);
        for (let s = 0; s < 10; s++) {
          ctx.fillStyle = (s < segs)
            ? (s >= 8 ? '#4ade80' : (s >= 4 ? '#facc15' : '#f59e0b'))
            : '#1e293b';
          ctx.fillRect(24 + s * 27, 46, 22, 8);
        }

        // Live Shortwave Receiver Waveform (jagged static off-station -> voice wave on lock)
        ctx.strokeStyle = d.voiceLocked ? (d.voiceSpeaking ? '#4ade80' : '#38bdf8') : '#f59e0b';
        ctx.lineWidth = 2;
        ctx.beginPath();
        for (let x = 22; x <= 298; x += 4) {
          const ph = t * 0.025 + x * 0.14;
          const noise = Math.sin(ph * 3.7) * Math.cos(ph * 7.3);
          const voice = Math.sin(ph) * (d.voiceSpeaking ? 19 : 4);
          const amp = d.voiceLocked ? (voice + noise * 3.5) : (noise * (14 - sig * 5));
          const y = 84 + amp;
          if (x === 22) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.stroke();

        // 4-Digit Override PIN Entry Boxes
        const entered = d.voiceEntered || '';
        for (let i = 0; i < 4; i++) {
          const bx = 26 + i * 70;
          const by = 126;
          const filled = i < entered.length;
          ctx.fillStyle = '#0c121d';
          ctx.strokeStyle = filled ? '#4ade80' : '#38bdf8';
          ctx.lineWidth = 3;
          ctx.fillRect(bx, by, 58, 72);
          ctx.strokeRect(bx, by, 58, 72);

          ctx.fillStyle = filled ? '#f8fafc' : '#475569';
          ctx.font = 'bold 40px Menlo, monospace';
          ctx.textAlign = 'center';
          ctx.fillText(filled ? entered[i] : '_', bx + 29, by + 50);
        }

        ctx.fillStyle = '#94a3b8';
        ctx.font = 'bold 12px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('[*] CLEAR    [#] REPLAY', 160, 222);
      }

      // Fault flash overlay on strike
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
