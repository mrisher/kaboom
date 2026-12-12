// ============================================================================
// sim/core/seed_generator.js — Deterministic TM-31 Bomb Spec Generator
// Given a 32-bit seed, derives Model Series/Lot, OLED features, and exact
// multi-step rules for all 5 sequential stages (shared by CoreS3 & Cardputer).
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  // Pin encoding: 0..5 = 0xA1..0xA6, 6..11 = 0xB1..0xB6
  function pinName(pinIdx) {
    if (pinIdx < 0 || pinIdx > 11) return '--';
    return pinIdx < 6 ? ('0xA' + (pinIdx + 1)) : ('0xB' + (pinIdx - 5));
  }

  function pinRow(pinIdx) { return pinIdx < 6 ? 0 : 1; }   // 0=0xA, 1=0xB
  function pinCol(pinIdx) { return (pinIdx % 6) + 1; }     // 1..6
  function makePin(row, col) { return row * 6 + (col - 1); }

  function swapRow(pinIdx) {
    return makePin(1 - pinRow(pinIdx), pinCol(pinIdx));
  }

  function mirrorCol(pinIdx) {
    return makePin(pinRow(pinIdx), 7 - pinCol(pinIdx));
  }

  function sameBridge(a, b) {
    return (a.fromPin === b.fromPin && a.toPin === b.toPin) ||
           (a.fromPin === b.toPin && a.toPin === b.fromPin);
  }

  // Step 1 Lookup Table (Cols 1-3, Power Bus Shunt): seriesIndex (0=MK2..3=MK5) x SER(on/off)
  const STEP1_TABLE = [
    // MK2: SER+ -> 0xA1-0xA3, SER- -> 0xA1-0xB2
    { on: [makePin(0, 1), makePin(0, 3)], off: [makePin(0, 1), makePin(1, 2)] },
    // MK3: SER+ -> 0xA2-0xB3, SER- -> 0xB1-0xB3
    { on: [makePin(0, 2), makePin(1, 3)], off: [makePin(1, 1), makePin(1, 3)] },
    // MK4: SER+ -> 0xA2-0xA3, SER- -> 0xA3-0xB1
    { on: [makePin(0, 2), makePin(0, 3)], off: [makePin(0, 3), makePin(1, 1)] },
    // MK5: SER+ -> 0xB1-0xB2, SER- -> 0xA2-0xB1
    { on: [makePin(1, 1), makePin(1, 2)], off: [makePin(0, 2), makePin(1, 1)] },
  ];

  // Step 2 Lookup Table (Cols 4-6, Logic Bus Bypass): PAR(on/off) x USB(on/off)
  function lookupStep2Raw(parOn, usbOn) {
    if (parOn && usbOn)   return [makePin(0, 4), makePin(0, 6)]; // 0xA4-0xA6
    if (parOn && !usbOn)  return [makePin(0, 4), makePin(1, 5)]; // 0xA4-0xB5
    if (!parOn && usbOn)  return [makePin(0, 5), makePin(1, 6)]; // 0xA5-0xB6
    return [makePin(1, 4), makePin(1, 6)];                       // 0xB4-0xB6
  }

  function generateBombConfig(seed) {
    const rng = BombSim.createRng(seed >>> 0);
    const FF = BombSim.FeatureFlag;

    // 1. Model Series (MK2..MK5) & Manufacturing Lot (01..99)
    const seriesNum = rng.range(2, 6); // 2, 3, 4, 5
    const lotNum = rng.range(1, 100);  // 01..99
    const lotStr = String(lotNum).padStart(2, '0');
    const modelLot = `MK${seriesNum}-${lotStr}`;
    const lotTens = Math.floor(lotNum / 10);
    const lotOnes = lotNum % 10;

    // 2. Enabled / Disabled Subsystems on Bottom OLED
    const serOn = rng.range(0, 2) === 1;
    const parOn = rng.range(0, 2) === 1;
    const usbOn = rng.range(0, 2) === 1;
    const netOn = rng.range(0, 2) === 1;

    let featureMask = 0;
    if (serOn) featureMask |= FF.SER;
    if (parOn) featureMask |= FF.PAR;
    if (usbOn) featureMask |= FF.USB;
    if (netOn) featureMask |= FF.NET;

    const features = [
      { name: 'SER', on: serOn },
      { name: 'PAR', on: parOn },
      { name: 'USB', on: usbOn },
      { name: 'NET', on: netOn },
    ];
    const enabledCount = features.filter(f => f.on).length;
    const barcodeBits = rng.nextU32();

    // 3. Stage 1 — Empty-Start FH206 Patchboard Sequence + Errata
    const busVoltage = rng.range(0, 2) === 1 ? 48 : 24;
    const errata31RowSwap = (lotNum >= 50) && !usbOn; // Errata 3.1: swap 0xA<->0xB on Step 2
    const errata74Mirror  = netOn;                    // Errata 7.4: mirror 1<->6, 2<->5, 3<->4 on ALL steps

    const s1Entry = STEP1_TABLE[seriesNum - 2];
    const raw1 = serOn ? s1Entry.on.slice() : s1Entry.off.slice();
    let raw2 = lookupStep2Raw(parOn, usbOn).slice();

    // Apply Errata 3.1 BEFORE Step 3 open-pin scan (so Step 3 checks actual physical occupied pins!)
    if (errata31RowSwap) {
      raw2 = [swapRow(raw2[0]), swapRow(raw2[1])];
    }

    const rawSteps = [
      { label: 'SHUNT',  fromPin: raw1[0], toPin: raw1[1] },
      { label: 'BYPASS', fromPin: raw2[0], toPin: raw2[1] },
    ];

    // Step 3 (ONLY on 48V bus): Lowest open 0xA pin in Cols 1-3 <-> Highest open 0xB pin in Cols 4-6
    if (busVoltage === 48) {
      const used = new Set([raw1[0], raw1[1], raw2[0], raw2[1]]);
      let lowA = -1;
      for (let c = 1; c <= 3; c++) {
        const p = makePin(0, c);
        if (!used.has(p)) { lowA = p; break; }
      }
      let highB = -1;
      for (let c = 6; c >= 4; c--) {
        const p = makePin(1, c);
        if (!used.has(p)) { highB = p; break; }
      }
      rawSteps.push({ label: 'DISCHARGE', fromPin: lowA, toPin: highB });
    }

    // Apply Errata 7.4 (Mirrored Header) to all steps if NET+
    const patchSteps = rawSteps.map(s => ({
      label: s.label,
      fromPin: errata74Mirror ? mirrorCol(s.fromPin) : s.fromPin,
      toPin:   errata74Mirror ? mirrorCol(s.toPin)   : s.toPin,
    }));

    // 4. Stage 2 — Simon Glyph (0..5) + 4-step color sequence
    const simonGlyphId = rng.range(0, BombSim.SIMON_GLYPHS.length);
    const simonSequence = [
      rng.range(0, 3),
      rng.range(0, 3),
      rng.range(0, 3),
      rng.range(0, 3),
    ];

    // 5. Stage 3 — Safe Cracker 3-step combo on 0..23 ring (CW -> CCW -> CW)
    const safeTargets = [
      (lotTens * 2 + seriesNum) % 24,
      (lotOnes * 2 + (serOn ? 11 : 5)) % 24,
      ((lotTens + lotOnes) * 2 + (parOn ? 15 : 3)) % 24,
    ];
    if (safeTargets[1] === safeTargets[0]) safeTargets[1] = (safeTargets[1] + 6) % 24;
    if (safeTargets[2] === safeTargets[1]) safeTargets[2] = (safeTargets[2] + 6) % 24;
    const safeDirs = [1, -1, 1];

    // 6. Stage 4 — Morse word & reply
    const morseEntry = BombSim.MORSE_TABLE[rng.range(0, BombSim.MORSE_TABLE.length)];

    // 7. Stage 5 — Final 4-Digit Override PIN
    //    [Model Series 2-5] [Lot Last Digit 0-9] [Enabled Feature Count 0-4] [Morse PIN #4]
    const finalPin = `${seriesNum}${lotOnes}${enabledCount}${morseEntry.pinDigit}`;

    return {
      seed: seed >>> 0,
      seriesNum,
      lotNum,
      lotStr,
      lotTens,
      lotOnes,
      modelLot,
      serOn,
      parOn,
      usbOn,
      netOn,
      featureMask,
      features,
      enabledCount,
      barcodeBits,
      busVoltage,
      errata31RowSwap,
      errata74Mirror,
      patchSteps,
      simonGlyphId,
      simonSequence,
      safeTargets,
      safeDirs,
      morseEntry,
      finalPin,
    };
  }

  BombSim.pinName = pinName;
  BombSim.sameBridge = sameBridge;
  BombSim.generateBombConfig = generateBombConfig;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
