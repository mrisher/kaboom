// ============================================================================
// sim/test_engine.js — Headless Node verification of pure sim/core/ engine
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

function testFullDefusalFlow() {
  const engine = BombSim.createGameEngine(0xCAFEBABE);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();

  // Initialize patch wires from engine config
  inp.patchWires = engine.config.initialPatchWires.map(w => ({ ...w }));

  // 1. Starts armed with lid closed
  step(engine, inp, out, 5);
  assert.strictEqual(engine.phase, BombSim.GamePhase.ARMED_CLOSED);

  // 2. Open lid -> RUNNING
  inp.lidClosed = false;
  step(engine, inp, out, 1);
  assert.strictEqual(engine.phase, BombSim.GamePhase.RUNNING);

  // 3. Careful tilt -> bottom OLED readable, no IMU strike
  inp.tiltDeg = 60;
  inp.angularRateDegS = 20; // < 45 deg/s
  step(engine, inp, out, 10);
  assert.strictEqual(out.bottomOled.visible, true);
  assert.strictEqual(engine.strikes, 0);
  inp.tiltDeg = 0;
  inp.angularRateDegS = 0;
  step(engine, inp, out, 5);

  // 4. Solve Patchboard according to deterministic rule
  const rule = engine.config.patchRule;
  const targetWire = inp.patchWires.find(w => w.colorId === rule.wireColorId);
  if (rule.action === 'PULL') {
    targetWire.fromPin = -1;
    targetWire.toPin = -1;
  } else {
    targetWire.fromPin = rule.targetA;
    targetWire.toPin = rule.targetB;
  }
  inp.patchChanged = true;
  step(engine, inp, out, 1);
  assert.strictEqual(engine.patch.solved, true, 'Patch should be solved');

  // 5. Solve Simon (stages 1..4)
  for (let stage = 1; stage <= 4; stage++) {
    for (let i = 0; i < stage; i++) {
      const flashColor = engine.config.simonSequence[i];
      const pressColor = BombSim.translateSimonColor(flashColor, engine.config.serialHasVowel, engine.strikes);
      inp.simonBtnPressed[pressColor] = true;
      step(engine, inp, out, 2);
    }
  }
  assert.strictEqual(engine.simon.solved, true, 'Simon should be solved');

  // 6. Solve Safe Cracker (3 alternating turns: CW -> CCW -> CW + hold 850 ms)
  for (let s = 0; s < 3; s++) {
    const dir = engine.config.safeDirs[s];
    const target = engine.config.safeTargets[s];
    // Turn step by step in required direction until reaching target
    let guard = 0;
    do {
      inp.encoderDelta = dir;
      step(engine, inp, out, 1);
      guard++;
    } while (engine.safe.pos !== target && guard < 30);
    assert.strictEqual(engine.safe.pos, target);
    // Hold for 900 ms (45 ticks)
    step(engine, inp, out, 45);
  }
  assert.strictEqual(engine.safe.solved, true, 'Safe should be solved');

  // 7. Solve Morse TX by tapping the expected 2-letter reply
  const reply = engine.config.morseEntry.reply;
  for (let li = 0; li < reply.length; li++) {
    const code = BombSim.MORSE_ALPHA[reply[li]];
    for (let si = 0; si < code.length; si++) {
      const holdTicks = (code[si] === '-') ? 18 : 5; // 360 ms dash vs 100 ms dot
      inp.morseBtnDown = true;
      step(engine, inp, out, holdTicks);
      inp.morseBtnDown = false;
      step(engine, inp, out, 5); // 100 ms intra-letter gap
    }
    step(engine, inp, out, 46); // 920 ms inter-letter gap -> decodes letter
  }
  assert.strictEqual(engine.morse.solved, true, 'Morse should be solved');

  // 8. Enter Final 4-digit PIN + '#'
  const pin = engine.config.finalPin;
  for (let i = 0; i < pin.length; i++) {
    inp.keypadKeyPressed = pin[i];
    step(engine, inp, out, 2);
  }
  inp.keypadKeyPressed = '#';
  step(engine, inp, out, 1);

  assert.strictEqual(engine.keypad.solved, true, 'Keypad should be solved');
  assert.strictEqual(engine.phase, BombSim.GamePhase.DEFUSED, 'Bomb should be DEFUSED');

  // 9. Close lid -> resets with a brand-new seed
  const prevSeed = engine.config.seed;
  inp.lidClosed = true;
  step(engine, inp, out, 1);
  assert.strictEqual(engine.phase, BombSim.GamePhase.ARMED_CLOSED);
  assert.notStrictEqual(engine.config.seed, prevSeed, 'Closing lid should advance seed');

  console.log(`PASS testFullDefusalFlow (serial=${engine.config.serial}, pin=${pin})`);
}

function testImuStrikeAndExplosion() {
  const engine = BombSim.createGameEngine(0x12345678);
  const inp = BombSim.createInputState();
  const out = BombSim.createOutputState();
  inp.patchWires = engine.config.initialPatchWires.map(w => ({ ...w }));

  // Open lid
  inp.lidClosed = false;
  step(engine, inp, out, 1);

  // Jerk bomb hard (> 45 deg/s) until IMU strike triggers
  inp.angularRateDegS = 140;
  step(engine, inp, out, 40); // 800 ms -> heat exceeds 100
  assert.strictEqual(engine.strikes, 1, 'Violent shake should cause 1 IMU strike');
  inp.angularRateDegS = 0;

  // Trigger 2 more wrong PIN strikes -> EXPLODED
  for (let k = 0; k < 2; k++) {
    for (const ch of '0000#') {
      inp.keypadKeyPressed = ch;
      step(engine, inp, out, 1);
    }
  }
  assert.strictEqual(engine.strikes, 3);
  assert.strictEqual(engine.phase, BombSim.GamePhase.EXPLODED, '3 strikes should detonate bomb');
  console.log('PASS testImuStrikeAndExplosion');
}

function testDeterminismAcrossSeeds() {
  const a = BombSim.generateBombConfig(0xDEADBEEF);
  const b = BombSim.generateBombConfig(0xDEADBEEF);
  assert.deepStrictEqual(a, b, 'Same seed must produce identical config for CoreS3 & Cardputer');
  console.log(`PASS testDeterminismAcrossSeeds (serial=${a.serial}, patch=${a.patchRule.summary})`);
}

testDeterminismAcrossSeeds();
testFullDefusalFlow();
testImuStrikeAndExplosion();
console.log('ALL SIM CORE TESTS PASSED!');
