// ============================================================================
// sim/test_engine.js — Multi-Difficulty End-to-End Verification Suite
// Tests EASY, NORMAL, and HARD across all 5 redesigned stages + 300-seed checks.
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
require(path.join(coreDir, 'puzzle_morse.js'));
require(path.join(coreDir, 'puzzle_keypad.js'));
require(path.join(coreDir, 'puzzle_voice.js'));
const BombSim = require(path.join(coreDir, 'game_engine.js'));

const DT = BombSim.TICK_MS; // 20 ms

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
    }
  }
  console.log('PASS test300SeedsInvariants (Patch + MorseNonWrap + StroopBoxes)');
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
  assert.strictEqual(engine.stage, BombSim.StageId.MORSE);
  step(engine, inp, out, 25);

  // Stage 4: Morse (test ultra-fast 1-tick dots AND normal holds!)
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
  assert.strictEqual(engine.stage, BombSim.StageId.KEYPAD);
  step(engine, inp, out, 25);

  // Stage 5: Stroop Override Test on 12-Key Keypad
  for (let r = 0; r < engine.keypad.rounds.length; r++) {
    const cur = engine.keypad.rounds[r];
    const exp = BombSim.computeStroopExpected(cur, engine.config.parOn, diff.stroopParMirrorsSlots);
    inp.keypadKeyPressed = exp.key;
    step(engine, inp, out, 2);
  }
  assert.strictEqual(engine.keypad.solved, true);

  // Optional Stage 6: Shortwave Numbers Station Tuner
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
  console.log(`PASS testFullDefusalAtDifficulty [${diff.name}] (model=${engine.config.modelLot}, scope=${p.readingCode}, morse=${engine.config.morse.targetWord}/${raw}, voice=${engine.config.voicePin.enabled ? ('ch' + engine.config.voicePin.targetChan + ':' + engine.config.voicePin.words.join('') + '=>' + engine.config.voicePin.expectedPin) : 'OFF'})`);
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

testPatchCollisionFreedom300Seeds();
testFullDefusalAtDifficulty(BombSim.DifficultyId.EASY,   0x10101010);
testFullDefusalAtDifficulty(BombSim.DifficultyId.NORMAL, 0xCAFEBABE);
testFullDefusalAtDifficulty(BombSim.DifficultyId.HARD,   0xDEADBEEF);
testHardModeThreeStrikeCap();
testBootFaultWhenWiresPresent();
console.log('ALL MULTI-DIFFICULTY TESTS PASSED!');
