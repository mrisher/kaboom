// ============================================================================
// sim/platform/cores3_canvas.js — Diegetic 320x240 CoreS3 CRT Renderer
// Mirrors M5GFX / LGFX_Sprite vector drawing primitives on CoreS3 IPS display:
//   Stage 1 (PATCH):  Live Multimeter Scope (AWAITING PROBE -> 4 waveforms!)
//   Stage 2 (SIMON):  Steady cyan schematic glyph + PHASE NORMAL/INVERTED
//   Stage 3 (SAFE):   Bold capitalized homophone word (NO POS HUD!)
//   Stage 4 (MORSE):  3x3 Word Grid (dots on EASY, 2-letter on NORMAL, word on HARD)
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

  function simonGlyphSvg(glyphId) {
    const shapes = [
      `<circle cx="32" cy="32" r="20"/><line x1="6" y1="32" x2="23" y2="32"/><line x1="41" y1="32" x2="58" y2="32"/><line x1="32" y1="6" x2="32" y2="23"/><line x1="32" y1="41" x2="32" y2="58"/><circle cx="32" cy="32" r="3.5" fill="currentColor"/>`,
      `<polygon points="32,15 54,52 10,52"/><line x1="32" y1="15" x2="32" y2="52"/><circle cx="32" cy="8" r="3.2" fill="currentColor"/>`,
      `<polyline points="15,12 15,34 49,34 49,12"/><line x1="32" y1="8" x2="32" y2="54"/><line x1="18" y1="46" x2="46" y2="46"/>`,
      `<polygon points="12,12 52,12 12,52 52,52"/><line x1="6" y1="32" x2="20" y2="32"/><line x1="44" y1="32" x2="58" y2="32"/>`,
      `<polygon points="32,8 56,32 32,56 8,32"/><polyline points="16,32 24,24 32,40 40,24 48,32"/>`,
      `<circle cx="32" cy="32" r="18"/><line x1="9" y1="55" x2="55" y2="9"/><circle cx="13" cy="13" r="3.5" fill="currentColor"/><circle cx="51" cy="51" r="3.5" fill="currentColor"/>`,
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
        ctx.fillText(d.patchProbed ? (d.patchProbePulled ? 'PROBE: PULLED' : 'PROBE: LIVE') : '0xA / 0xB', 306, 28);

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
      // STAGE 4: MORSE — 3x3 Word Grid (No decoded TX spoiler!)
      // ====================================================================
      } else if (d.stage === Stage.MORSE) {
        ctx.fillStyle = '#040910';
        ctx.fillRect(0, 0, 320, 240);

        const padX = 10, padY = 10, gap = 6;
        const cellW = (320 - padX * 2 - gap * 2) / 3;
        const cellH = (204 - padY - gap * 2) / 3;

        for (let idx = 0; idx < 9; idx++) {
          const item = d.morseGrid[idx];
          if (!item) continue;
          const r = Math.floor(idx / 3);
          const c = idx % 3;
          const x = padX + c * (cellW + gap);
          const y = padY + r * (cellH + gap);

          ctx.fillStyle = '#0d1724';
          ctx.strokeStyle = '#334155';
          ctx.lineWidth = 1.5;
          ctx.fillRect(x, y, cellW, cellH);
          ctx.strokeRect(x, y, cellW, cellH);

          ctx.textAlign = 'center';
          ctx.fillStyle = '#f8fafc';
          ctx.font = 'bold 20px Menlo, monospace';
          const wordY = (d.morseShowRawDots || d.morseShowReplyCode) ? (y + 27) : (y + 39);
          ctx.fillText(item.word, x + cellW / 2, wordY);

          if (d.morseShowRawDots) {
            // EASY mode: show raw dots & dashes directly in the grid cell!
            const pretty = item.pattern.replace(/\./g, '·').replace(/-/g, '−');
            ctx.fillStyle = '#38bdf8';
            ctx.font = 'bold 15px Menlo, monospace';
            ctx.fillText(pretty, x + cellW / 2, y + 50);
          } else if (d.morseShowReplyCode) {
            // NORMAL mode: show 2-letter reply code in cell
            ctx.fillStyle = '#fb923c';
            ctx.font = 'bold 14px Menlo, monospace';
            ctx.fillText(item.reply, x + cellW / 2, y + 50);
          }
        }

        // Minimal analog TX indicator bar at bottom (shows tap count & dot/dash hold color — NO letters!)
        const [br, bg, bb] = d.morseBeaconColorRgb;
        ctx.fillStyle = d.morseBeaconOn ? `rgb(${br},${bg},${bb})` : '#1e293b';
        ctx.beginPath();
        ctx.arc(24, 224, 6, 0, Math.PI * 2);
        ctx.fill();

        ctx.fillStyle = d.morseTxDown ? (d.morseTxIsDash ? '#38bdf8' : '#f8fafc') : '#475569';
        ctx.font = 'bold 12px Menlo, monospace';
        ctx.textAlign = 'left';
        ctx.fillText(d.morseTxDown ? (d.morseTxIsDash ? 'TX: DASH (−)' : 'TX: DOT (·)') : `TX PULSES: ${d.morseTxTapCount}`, 42, 228);

      // ====================================================================
      // STAGE 5: KEYPAD — KTaNE "Memory" Screen (Big Top Digit + 4 Key Boxes)
      // ====================================================================
      } else if (d.stage === Stage.KEYPAD) {
        drawGrid('rgba(56, 189, 248, 0.12)');

        // Round progress dots on right edge
        for (let r = 0; r < d.memoryTotalRounds; r++) {
          ctx.fillStyle = r < d.memoryRound ? '#4ade80' : (r === d.memoryRound ? '#38bdf8' : '#334155');
          ctx.beginPath();
          ctx.arc(302, 34 + r * 22, 5.5, 0, Math.PI * 2);
          ctx.fill();
        }

        // Huge top display digit (1..4)
        ctx.fillStyle = '#07131f';
        ctx.strokeStyle = '#38bdf8';
        ctx.lineWidth = 2.5;
        ctx.fillRect(24, 20, 256, 108);
        ctx.strokeRect(24, 20, 256, 108);

        ctx.fillStyle = '#f8fafc';
        ctx.font = 'bold 74px Menlo, monospace';
        ctx.textAlign = 'center';
        ctx.fillText(String(d.memoryPromptDigit), 152, 99);

        // 4 shuffled key label boxes along bottom (Positions 1, 2, 3, 4)
        const boxW = 58, boxH = 66, startX = 24, gap = 8;
        for (let i = 0; i < 4; i++) {
          const bx = startX + i * (boxW + gap);
          const by = 148;
          ctx.fillStyle = '#0f172a';
          ctx.strokeStyle = '#64748b';
          ctx.lineWidth = 2;
          ctx.fillRect(bx, by, boxW, boxH);
          ctx.strokeRect(bx, by, boxW, boxH);

          ctx.fillStyle = '#38bdf8';
          ctx.font = 'bold 34px Menlo, monospace';
          ctx.fillText(d.memoryLabels[i] || '?', bx + boxW / 2, by + 46);
        }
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
