// ============================================================================
// sim/core/seed_generator.js — Deterministic Bomb Spec & Solution Generator
// Given a 32-bit seed, derives serial number, ports, and all 5 puzzle configs.
// Both CoreS3 and Cardputer Adv can run this identical function!
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  const LETTERS = 'ABCDEFGHJKLMNPQRSTUVWXYZ'; // No I/O ambiguity on 0.96" OLED
  const VOWELS  = 'AEU';

  function hasVowel(str) {
    for (let i = 0; i < str.length; i++) {
      if (VOWELS.indexOf(str[i]) !== -1) return true;
    }
    return false;
  }

  function pinName(pinIdx) {
    if (pinIdx < 0) return 'UNPLUGGED';
    if (pinIdx < 6) return 'A' + (pinIdx + 1);
    return 'B' + (pinIdx - 5);
  }

  /**
   * Generates a complete deterministic BombConfig from a 32-bit seed.
   */
  function generateBombConfig(seed) {
    const rng = BombSim.createRng(seed >>> 0);
    const PortFlag = BombSim.PortFlag;
    const MORSE_TABLE = BombSim.MORSE_TABLE;

    // 1. Serial Number: e.g. "K7A-492" (3 alphanum + '-' + 3 digits)
    const c0 = LETTERS[rng.range(0, LETTERS.length)];
    const c1 = String(rng.range(1, 10));
    const c2 = LETTERS[rng.range(0, LETTERS.length)];
    const d0 = rng.range(0, 10);
    const d1 = rng.range(0, 10);
    const d2 = rng.range(0, 10);
    const serial = `${c0}${c1}${c2}-${d0}${d1}${d2}`;
    const serialHasVowel = hasVowel(serial);
    const lastDigit = d2;
    const lastDigitOdd = (lastDigit % 2) === 1;

    // 2. Port plate flags (1 to 3 ports present)
    let portMask = 0;
    if (rng.range(0, 2)) portMask |= PortFlag.PARALLEL;
    if (rng.range(0, 2)) portMask |= PortFlag.SERIAL;
    if (rng.range(0, 2)) portMask |= PortFlag.USB;
    if (rng.range(0, 2)) portMask |= PortFlag.RJ45;
    if (portMask === 0) portMask |= PortFlag.USB;

    const portLabels = [];
    if (portMask & PortFlag.PARALLEL) portLabels.push('PAR');
    if (portMask & PortFlag.SERIAL)   portLabels.push('SER');
    if (portMask & PortFlag.USB)      portLabels.push('USB');
    if (portMask & PortFlag.RJ45)     portLabels.push('NET');

    const barcodeBits = rng.nextU32();

    // 3. Patchboard initial 4 jumpers on FH206 (A1..A6 = 0..5, B1..B6 = 6..11)
    // Start with 4 clean jumpers across columns 0..3:
    //   RED (0): A1-B1, BLUE (1): A2-B2, YELLOW (2): A3-B3, GREEN (3): A4-B4
    const initialPatchWires = [
      { colorId: 0, fromPin: 0, toPin: 6  }, // RED:    A1 <-> B1
      { colorId: 1, fromPin: 1, toPin: 7  }, // BLUE:   A2 <-> B2
      { colorId: 2, fromPin: 2, toPin: 8  }, // YELLOW: A3 <-> B3
      { colorId: 3, fromPin: 3, toPin: 9  }, // GREEN:  A4 <-> B4
    ];

    // Patchboard rule (transparent & fun for Expert manual):
    //   Rule 1: If PAR port present & last serial digit ODD -> Pull RED wire completely
    //   Rule 2: Else if serial has a VOWEL -> Re-patch BLUE wire to A5 <-> B6
    //   Rule 3: Else if SER port present -> Pull YELLOW wire completely
    //   Rule 4: Otherwise -> Re-patch GREEN wire to A6 <-> B5
    let patchRule;
    if ((portMask & PortFlag.PARALLEL) && lastDigitOdd) {
      patchRule = {
        ruleId: 1,
        action: 'PULL',
        wireColorId: 0, // RED
        targetA: -1,
        targetB: -1,
        summary: 'Pull RED wire (A1-B1)',
      };
    } else if (serialHasVowel) {
      patchRule = {
        ruleId: 2,
        action: 'REPATCH',
        wireColorId: 1, // BLUE
        targetA: 4,     // A5
        targetB: 11,    // B6
        summary: 'Move BLUE wire to A5 <-> B6',
      };
    } else if (portMask & PortFlag.SERIAL) {
      patchRule = {
        ruleId: 3,
        action: 'PULL',
        wireColorId: 2, // YELLOW
        targetA: -1,
        targetB: -1,
        summary: 'Pull YELLOW wire (A3-B3)',
      };
    } else {
      patchRule = {
        ruleId: 4,
        action: 'REPATCH',
        wireColorId: 3, // GREEN
        targetA: 5,     // A6
        targetB: 10,    // B5
        summary: 'Move GREEN wire to A6 <-> B5',
      };
    }

    // 4. Simon sequence (length 4, values 0=R, 1=Y, 2=B)
    const simonSequence = [
      rng.range(0, 3),
      rng.range(0, 3),
      rng.range(0, 3),
      rng.range(0, 3),
    ];

    // 5. Safe Cracker 3-step combo on 0..23 ring: CW -> CCW -> CW
    // Derived cleanly from serial + port flags so Expert can compute or read it!
    const safeTargets = [
      (d0 * 2 + 3) % 24,                         // Step 0 (CW)
      (24 + ((d1 * 2 + 9) % 24)) % 24,           // Step 1 (CCW)
      (d2 * 2 + (serialHasVowel ? 6 : 15)) % 24, // Step 2 (CW)
    ];
    // Ensure consecutive targets are never identical
    if (safeTargets[1] === safeTargets[0]) safeTargets[1] = (safeTargets[1] + 6) % 24;
    if (safeTargets[2] === safeTargets[1]) safeTargets[2] = (safeTargets[2] + 6) % 24;
    const safeDirs = [1, -1, 1]; // +1 = CW, -1 = CCW

    // 6. Morse word & reply code
    const morseEntry = MORSE_TABLE[rng.range(0, MORSE_TABLE.length)];

    // 7. Final 4-Digit Disarm PIN:
    //    Digit 1: First serial digit (c1)
    //    Digit 2: Last serial digit (d2)
    //    Digit 3: Count of ports on bottom plate (1..4)
    //    Digit 4: Morse table PIN digit
    const finalPin = `${c1}${d2}${portLabels.length}${morseEntry.pinDigit}`;

    return {
      seed: seed >>> 0,
      serial,
      serialHasVowel,
      lastDigit,
      lastDigitOdd,
      portMask,
      portLabels,
      barcodeBits,
      initialPatchWires,
      patchRule,
      simonSequence,
      safeTargets,
      safeDirs,
      morseEntry,
      finalPin,
    };
  }

  BombSim.pinName = pinName;
  BombSim.generateBombConfig = generateBombConfig;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
