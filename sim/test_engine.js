// ============================================================================
// sim/test_engine.js — Headless Node verification of sequential 5-stage engine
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
const BombSim = require(path.join(coreDir, 'game_engine.js'));

const DT = BombSim.TICK_MS; // 20 ms

function step(engine, inp, out, count = 1) {
  for (let i = 0; i < count; i++) {
    engine.tick(inp, out, DT);
    BombSim.clearEdgeInputs(inp);
  }
}

function testPatchInvariantsAcross200Seeds() {
  let saw48V = 0, sawE31 = 0, sawE74 = 0, sawBothErrata = 0;
  for (let s = 1; s <= 200; s++) {
    const cfg = BombSim.generateBombConfig((s * 0x9e3779b1) >>> 0);
    assert.ok(cfg.patchSteps.length === (cfg.busVoltage === 48 ? 3 : 2));
    if (cfg.busVoltage === 48) saw48V++;
    if (cfg.errata31RowSwap) sawE31++;
    if (cfg.errata74Mirror) sawE74++;
    if (cfg.errata31RowSwap && cfg.errata74Mirror) sawBothErrata++;

    // Every required bridge must use distinct valid pins 0..11 with ZERO overlap
    const usedPins = new Set();
    for (const st of cfg.patchSteps) {
      assert.ok(st.fromPin >= 0 && st.fromPin <= 11, `bad fromPin ${st.fromPin}`);
      assert.ok(st.toPin >= 0 && st.toPin <= 11, `bad toPin ${st.toPin}`);
      assert.notStrictEqual(st.fromPin, st.toPin, 'self-bridge');
      assert.ok(!usedPins.has(st.fromPin), `pin collision on seed ${s}`);
      assert.ok(!usedPins.has(st.toPin), `pin collision on seed ${s}`);
      usedPins.add(st.fromPin);
      usedPins.add(st.toPin);
    }
  }
  assert.ok(saw48V > 20 && sawE31 > 10 && sawE74 > 20 && sawBothErrata > 5);
  console.log(`PASS testPatchInvariantsAcross200Seeds (48V=${saw48V}, E3.1=${sawE31}, E7.4=${sawE74}, both=${sawBothErrata})`);
}

function testFullSequential5StageDefusal() {
  const engine = BombSim.createGameEngine(0xCAFEBABE);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();

  // 1. Starts closed -> open lid -> wait out boot transition
  step(engine, inp, out, 3);
  assert.strictEqual(engine.phase, BombSim.GamePhase.ARMED_CLOSED);

  inp.lidClosed = false;
  step(engine, inp, out, 20); // 400 ms clears boot glitch
  assert.strictEqual(engine.phase, BombSim.GamePhase.RUNNING);
  assert.strictEqual(engine.stage, BombSim.StageId.PATCH);

  // 2. Careful 180-deg flip -> bottom OLED readable, 0 strikes!
  inp.tiltDeg = 180;
  inp.angularRateDegS = 25;
  step(engine, inp, out, 10);
  assert.strictEqual(out.bottomOled.visible, true);
  assert.strictEqual(engine.strikes, 0);
  inp.tiltDeg = 0;
  inp.angularRateDegS = 0;

  // 3. Stage 1 (PATCH): test out-of-order rejection first (Step 2 before Step 1 = 1 strike!)
  const steps = engine.config.patchSteps;
  inp.patchAdded = { fromPin: steps[1].fromPin, toPin: steps[1].toPin };
  step(engine, inp, out, 1);
  assert.strictEqual(engine.strikes, 1, 'Out-of-order bypass before shunt must strike');

  // Now patch in exact required order
  for (let i = 0; i < steps.length; i++) {
    const br = { fromPin: steps[i].fromPin, toPin: steps[i].toPin };
    inp.patchBridges.push(br);
    inp.patchAdded = br;
    step(engine, inp, out, 2);
  }
  assert.strictEqual(engine.patch.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.SIMON);
  step(engine, inp, out, 25); // Wait out 450 ms CRT glitch transition

  // 4. Stage 2 (SIMON with cryptic glyph + odd strikes=1!)
  for (let stage = 1; stage <= 4; stage++) {
    for (let i = 0; i < stage; i++) {
      const flashColor = engine.config.simonSequence[i];
      const pressColor = BombSim.translateSimonColor(flashColor, engine.config.simonGlyphId, engine.strikes);
      inp.simonBtnPressed[pressColor] = true;
      step(engine, inp, out, 2);
    }
  }
  assert.strictEqual(engine.simon.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.SAFE);
  step(engine, inp, out, 25);

  // 5. Stage 3 (SAFE Cracker CW -> CCW -> CW)
  for (let s = 0; s < 3; s++) {
    const dir = engine.config.safeDirs[s];
    const target = engine.config.safeTargets[s];
    let guard = 0;
    do {
      inp.encoderDelta = dir;
      step(engine, inp, out, 1);
      guard++;
    } while (engine.safe.pos !== target && guard < 30);
    assert.strictEqual(engine.safe.pos, target);
    step(engine, inp, out, 45); // Hold 900 ms
  }
  assert.strictEqual(engine.safe.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.MORSE);
  step(engine, inp, out, 25);

  // 6. Stage 4 (MORSE TX)
  const reply = engine.config.morseEntry.reply;
  for (let li = 0; li < reply.length; li++) {
    const code = BombSim.MORSE_ALPHA[reply[li]];
    for (let si = 0; si < code.length; si++) {
      inp.morseBtnDown = true;
      step(engine, inp, out, code[si] === '-' ? 18 : 5);
      inp.morseBtnDown = false;
      step(engine, inp, out, 5);
    }
    step(engine, inp, out, 46);
  }
  assert.strictEqual(engine.morse.solved, true);
  assert.strictEqual(engine.stage, BombSim.StageId.KEYPAD);
  step(engine, inp, out, 25);

  // 7. Stage 5 (FINAL OVERRIDE PIN)
  for (const ch of engine.config.finalPin + '#') {
    inp.keypadKeyPressed = ch;
    step(engine, inp, out, 2);
  }
  assert.strictEqual(engine.keypad.solved, true);
  assert.strictEqual(engine.phase, BombSim.GamePhase.DEFUSED);

  // 8. Lid close resets cleanly with new seed
  const prevSeed = engine.config.seed;
  inp.lidClosed = true;
  step(engine, inp, out, 1);
  assert.strictEqual(engine.phase, BombSim.GamePhase.ARMED_CLOSED);
  assert.strictEqual(engine.stage, BombSim.StageId.PATCH);
  assert.notStrictEqual(engine.config.seed, prevSeed);

  console.log(`PASS testFullSequential5StageDefusal (model=${engine.config.modelLot}, steps=${steps.length}, pin=${engine.config.finalPin})`);
}

function testFiveStrikesDetonation() {
  const engine = BombSim.createGameEngine(0x12345678);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();

  inp.lidClosed = false;
  step(engine, inp, out, 20);

  // Pick a guaranteed-wrong bridge for Step 1
  const s0 = engine.config.patchSteps[0];
  const badBridge = { fromPin: 0, toPin: 11 };
  if (BombSim.sameBridge(badBridge, s0)) badBridge.toPin = 10;

  for (let k = 1; k <= 4; k++) {
    inp.patchAdded = badBridge;
    step(engine, inp, out, 1);
    assert.strictEqual(engine.strikes, k);
    assert.strictEqual(engine.phase, BombSim.GamePhase.RUNNING, `Should still run at ${k}/5 strikes`);
  }

  // 5th strike -> DETONATED!
  inp.patchAdded = badBridge;
  step(engine, inp, out, 1);
  assert.strictEqual(engine.strikes, 5);
  assert.strictEqual(engine.phase, BombSim.GamePhase.EXPLODED, '5th strike must detonate');
  console.log('PASS testFiveStrikesDetonation');
}

testPatchInvariantsAcross200Seeds();
testFullSequential5StageDefusal();
testFiveStrikesDetonation();
console.log('ALL SEQUENTIAL CORE TESTS PASSED!');
