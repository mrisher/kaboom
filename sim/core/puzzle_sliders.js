// ============================================================================
// sim/core/puzzle_sliders.js — Stage 6: Ping-Pong Sliders (CoreS3 touchscreen)
// Three vertical tracks sweep constantly; each has 5 numbered zones (1..5).
// The 3-digit disarm code (Expert manual rule from the bottom OLED) says which
// zone to stop each track at. Tap a track to engage its "brake": if the marker
// is inside that track's target zone it locks (green) — otherwise STRIKE.
// All 3 locked = solved.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  const SL = BombSim.SLIDERS;

  function wrap1to5(v) {
    return ((v - 1) % 5 + 5) % 5 + 1;
  }

  // Expert manual rule — one digit per slider, all wrapped 1..5:
  //   Slider 1: last digit of LOT  (+ 1 if SER+, + 2 if NET+)
  //   Slider 2: first digit of LOT (+ 1 if PAR+, + 2 if USB+)
  //   Slider 3: MK series number   (+ 2 if SER+, + 1 if PAR+, + 1 if USB+, + 1 if NET+)
  function computeSliderDigits(seriesNum, lotNum, flags, slidersUseFlags) {
    const f = (on) => (slidersUseFlags && on ? 1 : 0);
    const d1 = wrap1to5((lotNum % 10) + ((slidersUseFlags && flags.NET) ? 2 : 0) + f(flags.SER));
    const d2 = wrap1to5(Math.floor(lotNum / 10) + ((slidersUseFlags && flags.USB) ? 2 : 0) + f(flags.PAR));
    const d3 = wrap1to5(
      seriesNum +
      ((slidersUseFlags && flags.SER) ? 2 : 0) +
      ((slidersUseFlags && flags.PAR) ? 1 : 0) +
      ((slidersUseFlags && flags.USB) ? 1 : 0) +
      ((slidersUseFlags && flags.NET) ? 1 : 0)
    );
    return [d1, d2, d3];
  }

  // Track vertical span in screen px (mirrors cores3_canvas layout)
  function trackRect(i) {
    const total = SL.TRACK_W * 3;
    const gap = (320 - total) / 4;                 // centered columns
    const x = (320 - (total + gap * 2)) / 2 + i * (SL.TRACK_W + gap);
    return { x, y: SL.TOP_Y, w: SL.TRACK_W, h: SL.BOT_Y - SL.TOP_Y };
  }

  function createSliderState(config) {
    const targets = computeSliderDigits(
      config.seriesNum,
      config.lotNum,
      { SER: config.serOn, PAR: config.parOn, USB: config.usbOn, NET: config.netOn },
      config.difficulty.slidersUseFlags
    );
    return {
      solved: false,
      targets,                                   // [d1, d2, d3] zones 1..5
      locked: [false, false, false],
      posNorm: [0.22, 0.55, 0.86],               // 0..1 down the track
      dirUp: [false, true, false],               // false = moving down
      flashMs: [0, 0, 0],                        // green (lock) / red (miss) flashes
      flashType: [0, 0, 0],                      // 1 = good, 2 = bad
    };
  }

  // Marker center travel range as 0..1 of the track (inset by half marker height)
  const MARKER_HALF_PX = 5; // marker is 10 px tall

  function markerY(trackIdx, posNorm) {
    const rect = trackRect(trackIdx);
    const travel = rect.h - MARKER_HALF_PX * 2;
    return rect.y + MARKER_HALF_PX + posNorm * travel;
  }

  function updateSliderPuzzle(st, inp, out, cfg, dtMs, active) {
    const Haptic = BombSim.HapticEffect;
    const Sfx = BombSim.SoundEffect;
    const dtS = dtMs / 1000.0;
    const diff = cfg.difficulty;

    // Emit live track render state every tick (renderer reads coreDisplay)
    out.coreDisplay.sliderTracks = [0, 1, 2].map(i => ({
      posNorm: st.posNorm[i],
      dirUp: st.dirUp[i],
      locked: st.locked[i],
      targetZone: st.targets[i],
      flashMs: st.flashMs[i],
      flashType: st.flashType[i],
    }));

    if (st.solved) {
      return { solvedNow: false, strike: false, softRelay: false };
    }
    if (!active) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    for (let t = 0; t < 3; t++) {
      if (st.flashMs[t] > 0) st.flashMs[t] = Math.max(0, st.flashMs[t] - dtMs);
    }

    // ---- Ping-pong sweep of unlocked tracks ----
    const trackY0 = SL.TOP_Y + MARKER_HALF_PX;
    const trackY1 = SL.BOT_Y - MARKER_HALF_PX;
    const travelPx = trackY1 - trackY0;
    for (let t = 0; t < 3; t++) {
      if (st.locked[t]) continue;
      const speedPxS = diff.sliderSpeed * SL.SPEED_MULTS[t];
      const dy = speedPxS * dtS / travelPx;
      if (st.dirUp[t]) {
        st.posNorm[t] -= dy;
        if (st.posNorm[t] <= 0) {
          st.posNorm[t] = 0;
          st.dirUp[t] = false;
        }
      } else {
        st.posNorm[t] += dy;
        if (st.posNorm[t] >= 1) {
          st.posNorm[t] = 1;
          st.dirUp[t] = true;
        }
      }
    }

    // ---- Touch tap on a track ----
    if (inp.coreTouch && inp.coreTouch.tapped) {
      const tx = inp.coreTouch.x;
      const ty = inp.coreTouch.y;
      for (let t = 0; t < 3; t++) {
        if (st.locked[t]) continue;
        const rect = trackRect(t);
        if (tx >= rect.x - SL.TOUCH_MARGIN_PX && tx <= rect.x + rect.w + SL.TOUCH_MARGIN_PX &&
            ty >= rect.y - SL.TOUCH_MARGIN_PX && ty <= rect.y + rect.h + SL.TOUCH_MARGIN_PX) {
          const y = markerY(t, st.posNorm[t]);
          const zoneH = (SL.BOT_Y - SL.TOP_Y) / SL.ZONES;
          const zone = Math.min(SL.ZONES, Math.max(1, Math.ceil((y - SL.TOP_Y) / zoneH)));
          if (zone === st.targets[t]) {
            st.locked[t] = true;
            st.flashMs[t] = 600;
            st.flashType[t] = 1;
            out.soundCue = out.soundCue || Sfx.SLIDER_LOCK;
            out.hapticCue = out.hapticCue || Haptic.BUTTON_TAP;
            if (st.locked.every(Boolean)) {
              st.solved = true;
              out.eventLog.push('SLIDERS: All 3 tracks locked in target zones!');
              return { solvedNow: true, strike: false, softRelay: false };
            }
            out.eventLog.push(`SLIDERS: Track ${t + 1} locked in zone ${zone}.`);
            // Re-emit so the renderer shows the locked state this tick
            out.coreDisplay.sliderTracks[t].locked = true;
            return { solvedNow: false, strike: false, softRelay: true };
          }
          // Wrong zone: STRIKE, brief red flash, marker resumes sweeping
          st.flashMs[t] = 600;
          st.flashType[t] = 2;
          out.eventLog.push(`SLIDERS: Track ${t + 1} tapped at zone ${zone} (need ${st.targets[t]}) — STRIKE!`);
          return { solvedNow: false, strike: true, softRelay: false };
        }
      }
    }

    return { solvedNow: false, strike: false, softRelay: false };
  }

  BombSim.computeSliderDigits = computeSliderDigits;
  BombSim.createSliderState = createSliderState;
  BombSim.updateSliderPuzzle = updateSliderPuzzle;
  BombSim.sliderTrackRect = trackRect;
  BombSim.sliderMarkerY = markerY;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
