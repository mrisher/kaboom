// ============================================================================
// sim/test_engine.js — Multi-Difficulty End-to-End Verification Suite
// Tests TUTORIAL, NORMAL, and HARD across all 7 redesigned stages + 300-seed checks.
// Run with: node sim/test_engine.js
// ============================================================================
'use strict';

const assert = require('assert');
const path = require('path');

const coreDir = path.join(__dirname, 'core');
require(path.join(coreDir, 'config.js'));
require(path.join(coreDir, 'hal_interface.js'));
require(path.join(coreDir, 'rng.js'));
require(path.join(coreDir, 'seed_generator.js'));
require(path.join(coreDir, 'imu_guard.js'));
require(path.join(coreDir, 'puzzle_patch.js'));
require(path.join(coreDir, 'puzzle_simon.js'));
require(path.join(coreDir, 'puzzle_safe.js'));
require(path.join(coreDir, 'puzzle_labyrinth.js'));
require(path.join(coreDir, 'puzzle_morse.js'));
require(path.join(coreDir, 'puzzle_sliders.js'));
require(path.join(coreDir, 'puzzle_keypad.js'));
require(path.join(coreDir, 'puzzle_voice.js'));
const BombSim = require(path.join(coreDir, 'game_engine.js'));

const DT = BombSim.TICK_MS; // 20 ms
const LAB = BombSim.LABYRINTH;
const SL = BombSim.SLIDERS;

function step(engine, inp, out, count = 1) {
  for (let i = 0; i < count; i++) {
    engine.tick(inp, out, DT);
    BombSim.clearEdgeInputs(inp);
  }
}

function testPatchCollisionFreedom300Seeds() {
  for (let d = 0; d < 3; d++) {
    for (let s = 1; s <= 100; s++) {
      const cfg = BombSim.generateBombConfig((s * 0x9e3779b1) >>> 0, d);
      const p = cfg.patch;
      assert.ok(p.probeBridge.fromPin >= 0 && p.probeBridge.toPin <= 11);
      assert.ok(p.shuntBridge.fromPin >= 0 && p.shuntBridge.toPin <= 11);
      if (p.mustLeaveProbe) {
        const pins = new Set([p.probeBridge.fromPin, p.probeBridge.toPin, p.shuntBridge.fromPin, p.shuntBridge.toPin]);
        assert.strictEqual(pins.size, 4, `Pin collision on diff=${d} seed=${s} when leaving Probe #1!`);
      }
      // Verify Morse 3x3 grid shift NEVER wraps out of bounds!
      const m = cfg.morse;
      const bRow = Math.floor(m.beaconIdx / 3), bCol = m.beaconIdx % 3;
      const tRow = bRow + m.beaconColor.dRow * m.shiftDist;
      const tCol = bCol + m.beaconColor.dCol * m.shiftDist;
      assert.ok(tRow >= 0 && tRow <= 2 && tCol >= 0 && tCol <= 2, `Morse wrapped out of bounds on diff=${d} seed=${s}!`);
      assert.strictEqual(tRow * 3 + tCol, m.targetIdx);

      // Verify Stroop invariant: every round has 4 distinct box colors (0..3) and 4 distinct keys!
      for (const sr of cfg.stroopRounds) {
        const cols = new Set(sr.boxes.map(b => b.colorId));
        const keys = new Set(sr.boxes.map(b => b.key));
        assert.strictEqual(cols.size, 4, 'Stroop round must have all 4 distinct box colors');
        assert.strictEqual(keys.size, 4, 'Stroop round must have 4 distinct keys');
      }

      // Labyrinth: base hole in 1..9 and consistent with the manual rule
      const diff = BombSim.DIFFICULTY_PROFILES[d];
      assert.ok(cfg.labyrinth.baseHole >= 1 && cfg.labyrinth.baseHole <= 9, `Bad labyrinth hole on diff=${d} seed=${s}`);
      const expected = BombSim.computeLabBaseHole(cfg.labyrinth.boardId,
        diff.labUseFlags ? { SER: cfg.serOn, PAR: cfg.parOn, USB: cfg.usbOn, NET: cfg.netOn } : {});
      assert.strictEqual(cfg.labyrinth.baseHole, expected, `Labyrinth rule mismatch diff=${d} seed=${s}`);

      // Sliders: 3-digit code, each digit 1..5 and consistent with the manual rule
      const expectedDigits = BombSim.computeSliderDigits(cfg.seriesNum, cfg.lotNum,
        { SER: cfg.serOn, PAR: cfg.parOn, USB: cfg.usbOn, NET: cfg.netOn },
        diff.slidersUseFlags);
      assert.deepStrictEqual(cfg.sliderDigits, expectedDigits, `Slider rule mismatch diff=${d} seed=${s}`);
      for (const dg of cfg.sliderDigits) {
        assert.ok(dg >= 1 && dg <= 5, `Slider digit out of range on diff=${d} seed=${s}: ${dg}`);
      }
    }
  }
  console.log('PASS test300SeedsInvariants (Patch + MorseNonWrap + StroopBoxes + Labyrinth + Sliders)');
}

function testLabyrinthBoardsStatic() {
  for (let b = 0; b < LAB.BOARDS.length; b++) {
    for (const [wx, wy, ww, wh] of LAB.BOARDS[b].walls) {
      // Walls must live inside the playfield
      assert.ok(wx >= LAB.FIELD.x && wy >= LAB.FIELD.y &&
                wx + ww <= LAB.FIELD.x + LAB.FIELD.w + 1 &&
                wy + wh <= LAB.FIELD.y + LAB.FIELD.h + 1,
        `Wall outside playfield on board ${b}`);
      // No wall directly capping a hole
      for (const h of LAB.HOLES) {
        const cx = Math.max(wx, Math.min(h.x, wx + ww));
        const cy = Math.max(wy, Math.min(h.y, wy + wh));
        assert.ok(Math.hypot(h.x - cx, h.y - cy) >= LAB.HOLE_R + 4,
          `Wall too close to hole ${h.n} on board ${b}`);
      }
    }
    // Every hole reachable from the ball start on every board
    for (const h of LAB.HOLES) {
      const p = BombSim.planLabyrinthPath(b, LAB.BALL_START.x, LAB.BALL_START.y, h.x, h.y);
      assert.ok(p.length > 0, `Hole ${h.n} unreachable on board ${LAB.BOARDS[b].code}!`);
    }
  }
  console.log('PASS testLabyrinthBoardsStatic (walls in field, all 9 holes reachable x4 boards)');
}

// Steering driver: tilts the "box" toward the next BFS waypoint with speed
// management so the ball settles slowly enough to be captured by the well.
// Re-plans from the LIVE ball position every 8 ticks so stale waypoints from
// mid-run resets (wrong-hole strike) never cause corner-cutting into wells.
// Returns { solved, struck } — stops early once a strike fires.
function steerToHole(engine, inp, out, holeNum, maxTicks = 24000) {
  const st = engine.lab;
  const boardId = engine.config.seriesNum - 2;
  const hole = LAB.HOLES[holeNum - 1];
  let path = BombSim.planLabyrinthPath(boardId, st.x, st.y, hole.x, hole.y);
  assert.ok(path.length > 0, `No BFS path to hole ${hole.n} on board ${LAB.BOARDS[boardId].code}`);

  let wpi = 1; // path[0] is the ball's current cell
  let guard = 0;
  let struck = false;
  const strikesBefore = engine.strikes;
  while (!st.solved && !struck && guard++ < maxTicks) {
    // A wrong-hole strike teleports the ball back to the start pocket — replan
    if (engine.strikes > strikesBefore) {
      struck = true;
      break;
    }
    if (st.resetFlashMs > 0 && wpi > 1) {
      path = BombSim.planLabyrinthPath(boardId, st.x, st.y, hole.x, hole.y);
      wpi = 1;
    }
    // Periodic live re-plan keeps waypoints anchored to the actual ball cell
    if (guard % 8 === 0 && st.dropHoleIdx < 0) {
      path = BombSim.planLabyrinthPath(boardId, st.x, st.y, hole.x, hole.y);
      wpi = 1;
    }

    // Advance the waypoint pointer past waypoints already reached.
    // Acceptance 6 px keeps the ball >= ~11 px from non-goal hole centers
    // (planner dead zone is HOLE_R+6) — safely outside the 8 px capture radius.
    while (wpi < path.length - 1 &&
           Math.hypot(path[wpi].x - st.x, path[wpi].y - st.y) < 6) {
      wpi++;
    }

    const dx = hole.x - st.x;
    const dy = hole.y - st.y;
    const dist = Math.hypot(dx, dy);
    const speed = Math.hypot(st.vx, st.vy);
    const final = wpi >= path.length - 1;

    if (st.dropHoleIdx >= 0) {
      // Sinking — keep tilt level, let the well resolve
      inp.tiltPitchDeg = 0;
      inp.tiltRollDeg = 0;
    } else if (final) {
      if (dist < 30 && speed > LAB.CAPTURE_SPEED_PX_S - 25) {
        // Brake hard: tilt opposite the velocity
        inp.tiltPitchDeg = st.vy > 0 ? -25 : (st.vy < 0 ? 25 : 0);
        inp.tiltRollDeg = st.vx > 0 ? -25 : (st.vx < 0 ? 25 : 0);
      } else {
        const p = Math.min(1, dist / 22);
        inp.tiltPitchDeg = dist > 2 ? Math.sign(dy) * 30 * Math.max(0.55, p) : 0;
        inp.tiltRollDeg = dist > 2 ? Math.sign(dx) * 30 * Math.max(0.55, p) : 0;
      }
    } else {
      const wp = path[wpi];
      inp.tiltPitchDeg = Math.sign(wp.y - st.y) * 30;
      inp.tiltRollDeg = Math.sign(wp.x - st.x) * 30;
    }
    step(engine, inp, out, 1);
  }
  return { solved: st.solved, struck, ticks: guard };
}

function driveSliders(engine, inp, out) {
  const zoneH = (SL.BOT_Y - SL.TOP_Y) / SL.ZONES;
  for (let t = 0; t < 3; t++) {
    let guard = 0;
    while (!engine.sliders.locked[t] && guard++ < 6000) {
      const y = BombSim.sliderMarkerY(t, engine.sliders.posNorm[t]);
      const zone = Math.min(SL.ZONES, Math.max(1, Math.ceil((y - SL.TOP_Y) / zoneH)));
      const yz = SL.TOP_Y + zone * zoneH;
      const offBand = Math.abs(y - yz); // distance to the lower boundary
      const offBandTop = Math.abs(y - (yz - zoneH));
      if (zone === engine.sliders.targets[t] &&
          offBand > 3 && offBandTop > 3) {
        const rect = BombSim.sliderTrackRect(t);
        inp.coreTouch.x = Math.round(rect.x + rect.w / 2);
        inp.coreTouch.y = Math.round(rect.y + rect.h / 2);
        inp.coreTouch.tapped = true;
      }
      step(engine, inp, out, 1);
    }
    assert.ok(engine.sliders.locked[t], `Slider track ${t + 1} never locked (guard=${guard})`);
  }
  assert.strictEqual(engine.sliders.solved, true);
}

function testFullDefusalAtDifficulty(diffId, seed) {
  const engine = BombSim.createGameEngine(seed, diffId);
  const diff = engine.config.difficulty;
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();

  // Open lid & clear boot transition
  inp.lidClosed = false;
  step(engine, inp, out, 20);
  assert.strictEqual(engine.phase, BombSim.GamePhase.RUNNING);
  assert.strictEqual(engine.stage, BombSim.StageId.PATCH);

  // Stage 1: Patchbay (Live Multimeter Probing)
  const p = engine.config.patch;
  inp.patchBridges.push(p.probeBridge);
  inp.patchAdded = p.probeBridge;
  step(engine, inp, out, 2);
  assert.strictEqual(engine.patch.probed, true);
  assert.strictEqual(out.coreDisplay.patchReadingCode, p.readingCode);

  if (!p.mustLeaveProbe) {
    inp.patchBridges.length = 0;
    inp.patchRemoved = p.probeBridge;
    step(engine, inp, out, 2);
  }
  inp.patchBridges.push(p.shuntBridge);
  inp.patchAdded = p.shuntBridge;
  step(engine, inp, out, 2);
  assert.strictEqual(engine.patch.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.SIMON);
  step(engine, inp, out, 25);

  // Stage 2: Simon (3-Phase Glyph Handshake)
  for (let round = 1; round <= diff.simonMaxStage; round++) {
    for (let i = 0; i < round; i++) {
      const flash = engine.config.simonSequence[i];
      const press = BombSim.translateSimonColor(flash, engine.config.simonGlyphId, engine.strikes, diff.simonStrikeInversion);
      inp.simonBtnPressed[press] = true;
      step(engine, inp, out, 2);
    }
  }
  assert.strictEqual(engine.simon.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.SAFE);
  step(engine, inp, out, 25);

  // Stage 3: Safe Cracker (Homophones + Absolute/Delta, including overshoot recovery!)
  for (let s = 0; s < engine.safe.steps.length; s++) {
    const cur = engine.safe.steps[s];
    const target = BombSim.currentSafeTargetPos(engine.safe);
    let turns = 0;
    do {
      inp.encoderDelta = cur.dir;
      step(engine, inp, out, 1);
      turns++;
    } while (engine.safe.pos !== target && turns < 30);
    // Deliberately overshoot by 1 click, back up 2 clicks, and re-approach in required dir!
    inp.encoderDelta = cur.dir;     step(engine, inp, out, 1); // overshoot +1
    inp.encoderDelta = -cur.dir;    step(engine, inp, out, 1); // back to target (wrong dir)
    inp.encoderDelta = -cur.dir;    step(engine, inp, out, 1); // back 1 past target
    inp.encoderDelta = cur.dir;     step(engine, inp, out, 1); // re-approach in required dir!
    assert.strictEqual(engine.safe.pos, target);
    step(engine, inp, out, Math.ceil(diff.safeHoldMs / DT) + 2);
  }
  assert.strictEqual(engine.safe.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.LABYRINTH);
  step(engine, inp, out, 25);

  // Stage 4: IMU Tilt Labyrinth (drive the ball into the manual-rule target hole)
  let labRes;
  for (let retry = 0; retry < 3 && !engine.lab.solved; retry++) {
    const labTarget = BombSim.currentLabTargetHole(engine.config, engine.strikes);
    labRes = steerToHole(engine, inp, out, labTarget);
  }
  assert.strictEqual(engine.lab.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.MORSE);
  step(engine, inp, out, 25);

  // Stage 5: Morse (test ultra-fast 1-tick dots AND normal holds!)
  const raw = engine.config.morse.targetRawDots;
  const dashTicks = Math.ceil(diff.morseTxDashMs / DT) + 1;
  for (let i = 0; i < raw.length; i++) {
    if (raw[i] === '-') {
      inp.morseBtnDown = true;
      step(engine, inp, out, dashTicks);
      inp.morseBtnDown = false;
      step(engine, inp, out, 4);
    } else {
      // Alternate between 1-tick fast dots and sub-tick quick taps to verify ZERO dropped dots!
      if (i % 2 === 0) {
        inp.morseBtnDown = true;
        step(engine, inp, out, 1); // 20 ms fast dot!
        inp.morseBtnDown = false;
        step(engine, inp, out, 4);
      } else {
        inp.morseQuickTap = true;  // <20 ms click between ticks!
        step(engine, inp, out, 4);
      }
    }
  }
  step(engine, inp, out, 35); // Auto-submit pause
  assert.strictEqual(engine.morse.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.SLIDERS);
  step(engine, inp, out, 25);

  // Stage 6: Sliders (ping-pong tracks; wrong-zone tap must strike, then lock all 3)
  const t2 = 2; // Track C
  const y2 = BombSim.sliderMarkerY(t2, engine.sliders.posNorm[t2]);
  const zoneH = (SL.BOT_Y - SL.TOP_Y) / SL.ZONES;
  const zone2 = Math.min(SL.ZONES, Math.max(1, Math.ceil((y2 - SL.TOP_Y) / zoneH)));
  const strikesBefore = engine.strikes;
  if (zone2 !== engine.sliders.targets[t2]) {
    const rect = BombSim.sliderTrackRect(t2);
    inp.coreTouch.x = Math.round(rect.x + rect.w / 2);
    inp.coreTouch.y = Math.round(rect.y + rect.h / 2);
    inp.coreTouch.tapped = true;
    step(engine, inp, out, 2);
    assert.strictEqual(engine.strikes, strikesBefore + 1, 'Wrong-zone slider tap must STRIKE!');
  }
  driveSliders(engine, inp, out);
  assert.strictEqual(engine.sliders.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.KEYPAD);
  step(engine, inp, out, 25);

  // Stage 7: Stroop Override Test on 12-Key Keypad
  for (let r = 0; r < engine.keypad.rounds.length; r++) {
    const cur = engine.keypad.rounds[r];
    const exp = BombSim.computeStroopExpected(cur, engine.config.parOn, diff.stroopParMirrorsSlots);
    inp.keypadKeyPressed = exp.key;
    step(engine, inp, out, 2);
  }
  assert.strictEqual(engine.keypad.solved, true);

  // Optional Stage 8: Shortwave Numbers Station Tuner
  if (engine.config.voicePin.enabled) {
    assert.strictEqual(engine.stage, BombSim.StageId.VOICE_PIN);
    step(engine, inp, out, 25);
    // Tune rotary encoder to hidden shortwave target channel
    while (engine.voicePin.tunedChan !== engine.config.voicePin.targetChan) {
      inp.encoderDelta = 1;
      step(engine, inp, out, 1);
    }
    assert.strictEqual(out.coreDisplay.voiceLocked, true);
    for (const ch of engine.config.voicePin.expectedPin) {
      inp.keypadKeyPressed = ch;
      step(engine, inp, out, 2);
    }
    assert.strictEqual(engine.voicePin.solved, true);
  }
  assert.strictEqual(engine.phase, BombSim.GamePhase.DEFUSED);
  console.log(`PASS testFullDefusalAtDifficulty [${diff.name}] (model=${engine.config.modelLot}, scope=${p.readingCode}, lab=hole${BombSim.currentLabTargetHole(engine.config, engine.strikes)}, morse=${engine.config.morse.targetWord}/${raw}, sliders=${engine.config.sliderDigits.join('')}, voice=${engine.config.voicePin.enabled ? ('ch' + engine.config.voicePin.targetChan + ':' + engine.config.voicePin.words.join('') + '=>' + engine.config.voicePin.expectedPin) : 'OFF'})`);
}

function testHardModeThreeStrikeCap() {
  const engine = BombSim.createGameEngine(0x11223344, BombSim.DifficultyId.HARD);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();

  inp.lidClosed = false;
  step(engine, inp, out, 20);

  const badProbe = { fromPin: 0, toPin: 11 };
  for (let k = 1; k <= 2; k++) {
    inp.patchAdded = badProbe;
    step(engine, inp, out, 1);
    assert.strictEqual(engine.phase, BombSim.GamePhase.RUNNING);
  }
  inp.patchAdded = badProbe;
  step(engine, inp, out, 1);
  assert.strictEqual(engine.strikes, 3);
  assert.strictEqual(engine.phase, BombSim.GamePhase.EXPLODED);
  console.log('PASS testHardModeThreeStrikeCap');
}

function testBootFaultWhenWiresPresent() {
  assert.strictEqual(BombSim.pinName(0), 'TX-0');
  assert.strictEqual(BombSim.pinName(5), 'TX-5');
  assert.strictEqual(BombSim.pinName(6), 'RX-A');
  assert.strictEqual(BombSim.pinName(11), 'RX-F');

  const engine = BombSim.createGameEngine(0x12345678, BombSim.DifficultyId.NORMAL);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();

  // Pre-place a leftover wire before opening lid
  inp.patchBridges.push({ fromPin: 0, toPin: 6 });
  inp.lidClosed = false;
  step(engine, inp, out, 10);
  assert.strictEqual(engine.phase, BombSim.GamePhase.BOOT_FAULT);
  assert.strictEqual(engine.strikes, 0);
  assert.strictEqual(engine.remainingMs, engine.config.difficulty.initialTimeMs);
  assert.strictEqual(out.clockText, '----');

  // Remove the leftover wire -> arms cleanly into RUNNING!
  inp.patchBridges.length = 0;
  inp.patchRemoved = { fromPin: 0, toPin: 6 };
  step(engine, inp, out, 2);
  assert.strictEqual(engine.phase, BombSim.GamePhase.RUNNING);
  assert.strictEqual(engine.strikes, 0);
  console.log('PASS testBootFaultWhenWiresPresent');
}

function testLabyrinthMechanics() {
  // Manual-rule pure helpers
  assert.strictEqual(BombSim.computeLabBaseHole(0, {}), LAB.COURSE_BASE_HOLE[0]);
  assert.strictEqual(BombSim.computeLabBaseHole(0, { SER: true }), ((LAB.COURSE_BASE_HOLE[0] - 1 + 1) % 9) + 1);
  // HARD parity twist: +1 with odd strikes (9 wraps back to 1)
  const eng = BombSim.createGameEngine(0xBADA55, BombSim.DifficultyId.HARD);
  const base = eng.config.labyrinth.baseHole;
  assert.strictEqual(BombSim.currentLabTargetHole(eng.config, 0), base);
  assert.strictEqual(BombSim.currentLabTargetHole(eng.config, 1), ((base - 1 + 1) % 9) + 1);
  assert.strictEqual(BombSim.currentLabTargetHole(eng.config, 2), base);

  // Wrong-hole strike + ball respawn (NORMAL: no twist)
  const engine = BombSim.createGameEngine(0xFEEDFACE, BombSim.DifficultyId.NORMAL);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();
  inp.lidClosed = false;
  step(engine, inp, out, 20);
  engine.jumpToStage(BombSim.StageId.LABYRINTH);
  step(engine, inp, out, 40);
  const target = BombSim.currentLabTargetHole(engine.config, 0);
  const strikesBefore = engine.strikes;
  // Steer into a wrong hole. The waypoint driver may occasionally roll into the
  // (accidentally!) nearby target hole instead — retry other candidates on
  // fresh engines until one genuinely strikes, then verify strike + respawn.
  const candidates = LAB.HOLES.map(h => h.n).filter(n => n !== target);
  let struckRun = null;
  for (const wrongHole of candidates) {
    const eng2 = BombSim.createGameEngine(0xFEEDFACE, BombSim.DifficultyId.NORMAL);
    const inp2 = BombSim.createInputState();
    const out2 = BombSim.createOutputState();
    inp2.lidClosed = false;
    step(eng2, inp2, out2, 20);
    eng2.jumpToStage(BombSim.StageId.LABYRINTH);
    step(eng2, inp2, out2, 40);
    const res = steerToHole(eng2, inp2, out2, wrongHole);
    if (res.struck) {
      struckRun = { eng: eng2, inp: inp2, out: out2, wrongHole };
      break;
    }
  }
  assert.ok(struckRun, 'No wrong-hole candidate produced a STRIKE!');
  assert.strictEqual(struckRun.eng.strikes, strikesBefore + 1, 'Wrong hole must STRIKE!');
  assert.strictEqual(struckRun.eng.lab.x, LAB.BALL_START.x);
  assert.strictEqual(struckRun.eng.lab.y, LAB.BALL_START.y);
  assert.strictEqual(struckRun.eng.lab.solved, false);

  // Now steer into the real target -> solved
  steerToHole(struckRun.eng, struckRun.inp, struckRun.out, BombSim.currentLabTargetHole(struckRun.eng.config, struckRun.eng.strikes));
  assert.strictEqual(struckRun.eng.lab.solved, true);
  assert.strictEqual(struckRun.eng.stage, BombSim.StageId.MORSE);
  console.log(`PASS testLabyrinthMechanics (wrong-hole #${struckRun.wrongHole} strike + respawn + target solve)`);
}

function testSliderMechanics() {
  const wrap5 = v => ((v - 1) % 5 + 5) % 5 + 1;
  // Manual rule: digits wrap into 1..5 with and without flags
  // (lot 37, MK4, flags IGNORED -> [wrap(7), 3, 4] = [2, 3, 4]; wrap(0) -> 5)
  assert.deepStrictEqual(
    BombSim.computeSliderDigits(4, 37, { SER: true, PAR: false, USB: false, NET: false }, false),
    [2, 3, 4]
  );
  assert.deepStrictEqual(
    BombSim.computeSliderDigits(2, 20, { SER: true, PAR: false, USB: false, NET: false }, true),
    [wrap5((20 % 10) + 1), wrap5(Math.floor(20 / 10)), wrap5(2 + 2)] // = [1, 4, 4]
  );
  const engine = BombSim.createGameEngine(0x0DD0F00D, BombSim.DifficultyId.NORMAL);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();
  inp.lidClosed = false;
  step(engine, inp, out, 20);
  engine.jumpToStage(BombSim.StageId.SLIDERS);
  step(engine, inp, out, 40);
  assert.strictEqual(engine.stage, BombSim.StageId.SLIDERS);
  driveSliders(engine, inp, out);
  assert.strictEqual(engine.sliders.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.KEYPAD);
  console.log(`PASS testSliderMechanics (targets ${engine.config.sliderDigits.join('-')}, all 3 locked via touch taps)`);
}

testPatchCollisionFreedom300Seeds();
testLabyrinthBoardsStatic();
testFullDefusalAtDifficulty(BombSim.DifficultyId.TUTORIAL, 0x10101010);
testFullDefusalAtDifficulty(BombSim.DifficultyId.NORMAL, 0xCAFEBABE);
testFullDefusalAtDifficulty(BombSim.DifficultyId.HARD,   0xDEADBEEF);
testLabyrinthMechanics();
testSliderMechanics();
testHardModeThreeStrikeCap();
testBootFaultWhenWiresPresent();
console.log('ALL MULTI-DIFFICULTY TESTS PASSED!');
