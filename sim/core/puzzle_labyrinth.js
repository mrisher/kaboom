// ============================================================================
// sim/core/puzzle_labyrinth.js — Stage 4: IMU Tilt Labyrinth (virtual ball)
// The CoreS3 screen shows a 9-hole labyrinth; the Defuser physically tilts the
// whole bomb (BMI270 pitch/roll) to roll a ball into the target hole.
// Target hole is only knowable via the Expert manual rule (serial + flags).
// Mirrors "Labyrinth" dexterity puzzles — NO touchscreen input used.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  const LAB = BombSim.LABYRINTH;

  function wrap1to9(v) {
    return ((v - 1) % 9 + 9) % 9 + 1;
  }

  // Expert manual rule: course base hole from MK series, then flag shifts.
  // Course letter A=MK2 B=MK3 C=MK4 D=MK5; boardId = series - 2 (0..3).
  function computeLabBaseHole(boardId, flags) {
    let shift = 0;
    if (flags.SER) shift += LAB.FLAG_SHIFTS.SER;
    if (flags.PAR) shift += LAB.FLAG_SHIFTS.PAR;
    if (flags.USB) shift += LAB.FLAG_SHIFTS.USB;
    if (flags.NET) shift += LAB.FLAG_SHIFTS.NET;
    return wrap1to9(LAB.COURSE_BASE_HOLE[((boardId % 4) + 4) % 4] + shift);
  }

  // Live target hole: HARD twist shifts +1 whenever the strike counter is odd.
  function currentLabTargetHole(cfg, strikes) {
    const target = cfg.labyrinth.baseHole;
    return (cfg.difficulty.labStrikeParityTwist && (strikes % 2 === 1))
      ? wrap1to9(target + 1)
      : target;
  }

  function createLabyrinthState(config) {
    return {
      solved: false,
      x: LAB.BALL_START.x,
      y: LAB.BALL_START.y,
      vx: 0,
      vy: 0,
      dropHoleIdx: -1,
      dropMs: 0,
      resetFlashMs: 0,
    };
  }

  function boardWalls(boardId) {
    return LAB.BOARDS[((boardId % 4) + 4) % 4].walls;
  }

  function resolveCircleRect(px, py, rad, rx, ry, rw, rh) {
    const cx = Math.max(rx, Math.min(px, rx + rw));
    const cy = Math.max(ry, Math.min(py, ry + rh));
    const dx = px - cx;
    const dy = py - cy;
    const d2 = dx * dx + dy * dy;
    if (d2 >= rad * rad) return null;
    if (d2 < 1e-9) return { nx: 0, ny: 0, inside: true };
    const d = Math.sqrt(d2);
    return { nx: dx / d, ny: dy / d, inside: false };
  }

  // --- Deterministic BFS waypoint planner (8 px grid, ball-radius clearance) ---
  // Returns [{x, y}, ...] from (sx, sy) to (hx, hy), or [] if unreachable.
  // Cells near every hole EXCEPT the goal are blocked so homing paths never
  // cross another well (a slow ball nearby would fall in and strike!).
  function planLabyrinthPath(boardId, sx, sy, hx, hy) {
    const f = LAB.FIELD;
    const r = LAB.BALL_R;
    const CELL = 8;
    const COLS = Math.floor(f.w / CELL);
    const ROWS = Math.floor(f.h / CELL);
    const walls = boardWalls(boardId);
    const isGoalHole = (px, py) => Math.hypot(px - hx, py - hy) < LAB.HOLE_R + 2;
    const holeDeadR2 = (LAB.HOLE_R + 6) * (LAB.HOLE_R + 6);

    const cellBlocked = (x, y) => {
      for (const [wx, wy, ww, wh] of walls) {
        const cx = Math.max(wx, Math.min(x, wx + ww));
        const cy = Math.max(wy, Math.min(y, wy + wh));
        const dx = x - cx;
        const dy = y - cy;
        const clear = r + 2;
        if (dx * dx + dy * dy < clear * clear) return true;
      }
      // Ball center must stay >= ballR+1 inside the field border
      if (x - f.x < r + 1 || f.x + f.w - x < r + 1 ||
          y - f.y < r + 1 || f.y + f.h - y < r + 1) return true;
      // Keep well clear of every non-goal hole
      for (const h of LAB.HOLES) {
        if (isGoalHole(h.x, h.y)) continue;
        const dx = x - h.x, dy = y - h.y;
        if (dx * dx + dy * dy < holeDeadR2) return true;
      }
      return false;
    };

    // BFS from hole cell outward (finds the open cell nearest the hole center)
    function openCellNear(gx, gy) {
      for (let ring = 0; ring <= 3; ring++) {
        for (let dy = -ring; dy <= ring; dy++) {
          for (let dx = -ring; dx <= ring; dx++) {
            if (Math.max(Math.abs(dx), Math.abs(dy)) !== ring) continue;
            const nx = gx + dx;
            const ny = gy + dy;
            if (nx < 0 || ny < 0 || nx >= COLS || ny >= ROWS) continue;
            const px = f.x + nx * CELL + CELL / 2;
            const py = f.y + ny * CELL + CELL / 2;
            if (!cellBlocked(px, py)) return [nx, ny];
          }
        }
      }
      return null;
    }

    function toCellIdx(x, y) {
      const gx = Math.max(0, Math.min(COLS - 1, Math.floor((x - f.x) / CELL)));
      const gy = Math.max(0, Math.min(ROWS - 1, Math.floor((y - f.y) / CELL)));
      return [gx, gy];
    }

    const startCell = toCellIdx(sx, sy);
    const startProbe = openCellNear(...startCell);
    const holeCell = toCellIdx(hx, hy);
    const goalProbe = openCellNear(...holeCell);
    if (!startProbe || !goalProbe) return [];

    const startIdx = startProbe[1] * COLS + startProbe[0];
    const goalIdx = goalProbe[1] * COLS + goalProbe[0];
    if (startIdx === goalIdx) return [{ x: hx, y: hy }];

    const prev = new Int32Array(COLS * ROWS).fill(-1);
    const seen = new Uint8Array(COLS * ROWS);
    seen[startIdx] = 1;
    const queue = [startIdx];
    let head = 0;
    let found = false;
    while (head < queue.length && !found) {
      const cur = queue[head++];
      const cgx = cur % COLS;
      const cgy = (cur - cgx) / COLS;
      for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
        const nx = cgx + dx;
        const ny = cgy + dy;
        if (nx < 0 || ny < 0 || nx >= COLS || ny >= ROWS) continue;
        const ni = ny * COLS + nx;
        if (seen[ni]) continue;
        const px = f.x + nx * CELL + CELL / 2;
        const py = f.y + ny * CELL + CELL / 2;
        if (cellBlocked(px, py)) continue;
        seen[ni] = 1;
        prev[ni] = cur;
        if (ni === goalIdx) { found = true; break; }
        queue.push(ni);
      }
    }
    if (!found) return [];

    const path = [];
    for (let n = goalIdx; n !== -1; n = prev[n]) {
      path.push({ x: f.x + (n % COLS) * CELL + CELL / 2, y: f.y + Math.floor(n / COLS) * CELL + CELL / 2 });
    }
    path.reverse();
    path[0] = { x: sx, y: sy };
    path[path.length - 1] = { x: hx, y: hy };
    return path;
  }

  function labyrinthReachable(boardId, sx, sy, hx, hy) {
    return planLabyrinthPath(boardId, sx, sy, hx, hy).length > 0;
  }

  function updateLabyrinthPuzzle(st, inp, out, cfg, strikes, dtMs, active) {
    const Haptic = BombSim.HapticEffect;
    const Sfx = BombSim.SoundEffect;
    const dtS = dtMs / 1000.0;
    const walls = boardWalls(cfg.seriesNum - 2);
    const targetHole = currentLabTargetHole(cfg, strikes);

    const emit = () => {
      out.coreDisplay.labBallX = st.x;
      out.coreDisplay.labBallY = st.y;
      out.coreDisplay.labDropHoleIdx = st.dropHoleIdx;
      out.coreDisplay.labDropMs = st.dropMs;
      out.coreDisplay.labResetFlashMs = st.resetFlashMs;
      out.coreDisplay.labSolved = st.solved;
      out.coreDisplay.labTargetHole = targetHole;
      out.coreDisplay.labBoardId = cfg.seriesNum - 2;
    };

    if (st.resetFlashMs > 0) st.resetFlashMs = Math.max(0, st.resetFlashMs - dtMs);

    if (!active || st.solved) {
      emit();
      return { solvedNow: false, strike: false, softRelay: false };
    }

    // ---- Sinking animation completes BEFORE the hole is evaluated ----
    if (st.dropHoleIdx >= 0) {
      st.dropMs += dtMs;
      if (st.dropMs >= LAB.DROP_ANIM_MS) {
        const hole = LAB.HOLES[st.dropHoleIdx];
        if (hole.n === targetHole) {
          st.solved = true;
          emit();
          out.eventLog.push(`LABYRINTH: Ball dropped into hole ${hole.n} — TARGET HIT!`);
          return { solvedNow: true, strike: false, softRelay: false };
        }
        // Wrong hole: STRIKE + ball respawns at the start pocket
        st.x = LAB.BALL_START.x;
        st.y = LAB.BALL_START.y;
        st.vx = 0;
        st.vy = 0;
        st.dropHoleIdx = -1;
        st.dropMs = 0;
        st.resetFlashMs = 900;
        out.soundCue = out.soundCue || Sfx.STRIKE;
        out.eventLog.push(`LABYRINTH: Ball fell into hole ${hole.n} (target hole ${targetHole}) — STRIKE!`);
        emit();
        return { solvedNow: false, strike: true, softRelay: false };
      }
      emit();
      return { solvedNow: false, strike: false, softRelay: false };
    }

    // ---- 2-axis ball physics from whole-box tilt ----
    const pitch = Math.max(-LAB.MAX_TILT_DEG, Math.min(LAB.MAX_TILT_DEG, inp.tiltPitchDeg || 0));
    const roll  = Math.max(-LAB.MAX_TILT_DEG, Math.min(LAB.MAX_TILT_DEG, inp.tiltRollDeg || 0));
    st.vx += Math.sin(roll  * Math.PI / 180) * LAB.ACCEL_PX_S2 * dtS;
    st.vy += Math.sin(pitch * Math.PI / 180) * LAB.ACCEL_PX_S2 * dtS;

    const damp = Math.max(0, 1 - LAB.FRICTION_PER_S * dtS);
    st.vx *= damp;
    st.vy *= damp;
    const speed = Math.hypot(st.vx, st.vy);
    if (speed > LAB.MAX_SPEED_PX_S) {
      const s = LAB.MAX_SPEED_PX_S / speed;
      st.vx *= s;
      st.vy *= s;
    }

    st.x += st.vx * dtS;
    st.y += st.vy * dtS;

    // ---- Collisions: field border + walls (reflect dominant axis, damped) ----
    const f = LAB.FIELD;
    const r = LAB.BALL_R;
    const BOUNCE = LAB.BOUNCE_REST;
    let bumped = false;

    function reflectAxis(domX) {
      if (domX) st.vx = -st.vx * BOUNCE;
      else st.vy = -st.vy * BOUNCE;
    }

    if (st.x < f.x + r)       { st.x = f.x + r;       reflectAxis(true);  bumped = true; }
    if (st.x > f.x + f.w - r) { st.x = f.x + f.w - r; reflectAxis(true);  bumped = true; }
    if (st.y < f.y + r)       { st.y = f.y + r;       reflectAxis(false); bumped = true; }
    if (st.y > f.y + f.h - r) { st.y = f.y + f.h - r; reflectAxis(false); bumped = true; }

    for (const [wx, wy, ww, wh] of walls) {
      const hit = resolveCircleRect(st.x, st.y, r, wx, wy, ww, wh);
      if (!hit) continue;
      if (hit.inside) {
        // Rare tunnel-through: push to the nearest rect edge
        const mLeft = st.x - wx, mRight = wx + ww - st.x;
        const mTop = st.y - wy, mBottom = wy + wh - st.y;
        const m = Math.min(mLeft, mRight, mTop, mBottom);
        if (m === mLeft)      { st.x = wx - r; }
        else if (m === mRight) { st.x = wx + ww + r; }
        else if (m === mTop)   { st.y = wy - r; }
        else                   { st.y = wy + wh + r; }
        continue;
      }
      // Push out of the wall along the contact normal, then reflect
      const cx = Math.max(wx, Math.min(st.x, wx + ww));
      const cy = Math.max(wy, Math.min(st.y, wy + wh));
      const dx = st.x - cx;
      const dy = st.y - cy;
      const d = Math.hypot(dx, dy) || 1;
      const push = r - d;
      st.x += (dx / d) * push;
      st.y += (dy / d) * push;
      reflectAxis(Math.abs(dx) >= Math.abs(dy));
      bumped = true;
    }
    if (bumped && speed > 70) {
      out.soundCue = out.soundCue || Sfx.DETENT;
      out.hapticCue = out.hapticCue || Haptic.DETENT_TICK;
    }

    // ---- Hole capture (slow ball with center inside the well rim) ----
    const ho = LAB.HOLES;
    for (let i = 0; i < ho.length; i++) {
      if (Math.hypot(st.x - ho[i].x, st.y - ho[i].y) <= LAB.HOLE_R - 3 &&
          speed <= LAB.CAPTURE_SPEED_PX_S) {
        st.dropHoleIdx = i;
        st.dropMs = 0;
        st.vx = 0;
        st.vy = 0;
        out.soundCue = out.soundCue || Sfx.HOLE_DROP;
        out.hapticCue = out.hapticCue || Haptic.BUTTON_TAP;
        emit();
        return { solvedNow: false, strike: false, softRelay: true };
      }
    }

    emit();
    return { solvedNow: false, strike: false, softRelay: false };
  }

  BombSim.computeLabBaseHole = computeLabBaseHole;
  BombSim.currentLabTargetHole = currentLabTargetHole;
  BombSim.createLabyrinthState = createLabyrinthState;
  BombSim.boardLabyrinthWalls = boardWalls;
  BombSim.planLabyrinthPath = planLabyrinthPath;
  BombSim.labyrinthReachable = labyrinthReachable;
  BombSim.updateLabyrinthPuzzle = updateLabyrinthPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
