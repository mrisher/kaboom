// ============================================================================
// sim/core/seed_generator.js — Deterministic Bomb Generator (Difficulty-Aware)
// Generates bottom OLED plate + all 5 redesigned stages from (seed, difficulty).
// Identical on CoreS3 and Cardputer Adv over ESP-NOW!
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  // Pin encoding: 0..5 = TX-0..TX-5, 6..11 = RX-A..RX-F
  const RX_LETTERS = 'ABCDEF';
  function pinName(pinIdx) {
    if (pinIdx < 0 || pinIdx > 11) return '--';
    return pinIdx < 6 ? ('TX-' + pinIdx) : ('RX-' + RX_LETTERS[pinIdx - 6]);
  }

  function sameBridge(a, b) {
    return (a.fromPin === b.fromPin && a.toPin === b.toPin) ||
           (a.fromPin === b.toPin && a.toPin === b.fromPin);
  }

  function bridgeUsesAnyPin(br, pinA, pinB) {
    return br.fromPin === pinA || br.fromPin === pinB ||
           br.toPin === pinA   || br.toPin === pinB;
  }

  function shuffleWithRng(arr, rng) {
    const out = arr.slice();
    for (let i = out.length - 1; i > 0; i--) {
      const j = rng.range(0, i + 1);
      const tmp = out[i];
      out[i] = out[j];
      out[j] = tmp;
    }
    return out;
  }

  function generateBombConfig(seed, difficultyId) {
    const diffIdx = (difficultyId !== undefined && difficultyId >= 0 && difficultyId < BombSim.DIFFICULTY_PROFILES.length)
      ? difficultyId
      : BombSim.DifficultyId.NORMAL;
    const diff = BombSim.DIFFICULTY_PROFILES[diffIdx];
    const rng = BombSim.createRng(((seed >>> 0) ^ (diffIdx * 0x517cc1b7)) >>> 0);
    const FF = BombSim.FeatureFlag;

    // 1. Model Series (MK2..MK5) & Lot (01..99)
    const seriesNum = rng.range(2, 6);
    const lotNum = rng.range(1, 100);
    const modelLot = `MK${seriesNum}-${String(lotNum).padStart(2, '0')}`;

    // 2. Bottom OLED Subsystems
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
    const barcodeBits = rng.nextU32();

    // 3. Stage 1 — Patchbay (Live Multimeter Probing)
    // Probe #1 column: MK2=1, MK3=2, MK4=3, MK5=4; Errata 1 (if NET+ & enabled): +2 cols!
    const baseProbeCol = seriesNum - 1; // 1..4
    const errata1ProbeShift = diff.patchAllowErrata1 && netOn;
    const probeCol = baseProbeCol + (errata1ProbeShift ? 2 : 0); // 1..6
    const probeBridge = { fromPin: probeCol - 1, toPin: (probeCol - 1) + 6 }; // TX-[c] - RX-[A..F]

    // Live CoreS3 Reading triggered when Probe #1 is plugged
    const reading = BombSim.PATCH_READINGS[rng.range(0, BombSim.PATCH_READINGS.length)];
    const errata2ReverseLeave = diff.patchAllowErrata2 && serOn;
    const mustLeaveProbe = diff.patchAlwaysLeaveProbe
      ? true
      : (errata2ReverseLeave ? !reading.leaveDefault : reading.leaveDefault);

    // Choose Shunt #2 (use collision-free fallback if Probe #1 stays in and occupies a pin)
    let shuntPins = reading.primary;
    if (mustLeaveProbe && bridgeUsesAnyPin(probeBridge, shuntPins[0], shuntPins[1])) {
      shuntPins = reading.fallback;
    }
    const shuntBridge = { fromPin: shuntPins[0], toPin: shuntPins[1] };

    const patchConfig = {
      probeCol,
      probeBridge,
      readingId: reading.id,
      readingCode: reading.code,
      errata1ProbeShift,
      errata2ReverseLeave,
      mustLeaveProbe,
      shuntBridge,
    };

    // 4. Stage 2 — Simon (6 glyphs on TUTORIAL/NORMAL, 16 glyphs on HARD)
    const simonGlyphId = rng.range(0, diff.simonGlyphPool || 6);
    const simonSequence = [];
    for (let i = 0; i < diff.simonMaxStage; i++) {
      simonSequence.push(rng.range(0, 3));
    }

    // 5. Stage 3 — Safe Cracker (Words + Absolute / Relative Delta)
    const wordPool = diff.safeUseHomophones ? BombSim.SAFE_WORDS_HOMOPHONE : BombSim.SAFE_WORDS_TUTORIAL;
    const pickedSafeWords = shuffleWithRng(wordPool, rng).slice(0, diff.safeTumblers);
    const safeSteps = pickedSafeWords.map(entry => {
      let dir = entry.dir;
      if (diff.safeNetReversesDir && netOn) dir = -dir;
      const mode = diff.safeAllowDeltas ? entry.mode : 'ABS';
      return {
        word: entry.word,
        dir,
        mode,
        val: entry.val,
      };
    });

    // 6. Stage 4 — Morse (3-Letter RGB Beacon + Non-Wrapping 3x3 Grid)
    const morseGrid = shuffleWithRng(BombSim.MORSE_GRID_WORDS, rng);
    const beaconColor = BombSim.MORSE_COLORS[rng.range(0, BombSim.MORSE_COLORS.length)];

    let shiftDist = 0;
    if (diff.morseUseColorOffset) {
      shiftDist = (diff.morseAllowDoubleShift && serOn) ? 2 : 1;
    }

    // Choose beacon cell (bRow, bCol) strictly inside bounds so shifting NEVER wraps!
    const minRow = beaconColor.dRow < 0 ? shiftDist : 0;
    const maxRow = beaconColor.dRow > 0 ? (2 - shiftDist) : 2;
    const minCol = beaconColor.dCol < 0 ? shiftDist : 0;
    const maxCol = beaconColor.dCol > 0 ? (2 - shiftDist) : 2;

    const bRow = rng.range(minRow, maxRow + 1);
    const bCol = rng.range(minCol, maxCol + 1);
    const beaconIdx = bRow * 3 + bCol;

    const tRow = bRow + beaconColor.dRow * shiftDist;
    const tCol = bCol + beaconColor.dCol * shiftDist;
    const targetIdx = tRow * 3 + tCol;
    const targetCell = morseGrid[targetIdx];

    const morseConfig = {
      grid: morseGrid,
      beaconIdx,
      beaconWord: morseGrid[beaconIdx].word,
      beaconColor,
      shiftDist,
      targetIdx,
      targetWord: targetCell.word,
      targetReply: targetCell.reply,
      targetPattern: targetCell.pattern,
      targetRawDots: targetCell.pattern.replace(/\s+/g, ''), // Gap-tolerant match string!
    };

    // 7. Stage 5 — Keypad (Stroop Override Test, 3..5 rounds)
    // Each round: a color WORD printed in an INK color (80% clashing, 20% matching trap!)
    // above 4 keypad key slots, each box tinted in one of the 4 distinct Stroop colors.
    const stroopKeyPool = diff.stroopIncludeSymbols
      ? ['1', '2', '3', '4', '5', '6', '7', '8', '9', '*', '0', '#']
      : ['1', '2', '3', '4'];
    const stroopRounds = [];
    for (let r = 0; r < diff.stroopRounds; r++) {
      const wordColorId = rng.range(0, 4);
      let inkColorId = rng.range(0, 4);
      // Keep ~75-80% clashing Stroop pairs, ~20-25% matching traps
      if (inkColorId === wordColorId && rng.range(0, 4) !== 0) {
        inkColorId = (wordColorId + 1 + rng.range(0, 3)) % 4;
      }
      const boxKeys = shuffleWithRng(stroopKeyPool, rng).slice(0, 4);
      const boxColors = shuffleWithRng([0, 1, 2, 3], rng);
      const boxes = [0, 1, 2, 3].map(i => ({ key: boxKeys[i], colorId: boxColors[i] }));
      stroopRounds.push({
        wordColorId,
        wordText: BombSim.STROOP_COLORS[wordColorId].name,
        inkColorId,
        boxes,
      });
    }

    // 8. Optional Shortwave Numbers Station (3-Word NATO Phrase + Hidden Frequency -> 4-Digit Code)
    const phraseIdx = rng.range(0, 16);
    const targetChan = rng.range(4, 21); // 4..20 (at least 4 clicks away from 0)
    const phr = BombSim.NATO_PHRASES[phraseIdx];
    const reversed = !!(diff.voiceUsbReversesPin && usbOn);
    const expectedPin = reversed ? phr.code.split('').reverse().join('') : phr.code;
    const voicePin = {
      enabled: !!diff.voicePinEnabled,
      reversed,
      phraseIdx,
      targetChan,
      words: phr.words.slice(),
      expectedPin,
    };

    // 9. Stage 4 — Labyrinth (course board from MK series; target hole via manual rule)
    const boardId = seriesNum - 2; // 0..3 -> boards A..D
    const flagsOn = { SER: serOn, PAR: parOn, USB: usbOn, NET: netOn };
    const labBaseHole = BombSim.computeLabBaseHole(boardId, diff.labUseFlags ? flagsOn : {});

    // 10. Stage 6 — Sliders (3-digit code via manual rule; targets 1..5)
    const sliderDigits = BombSim.computeSliderDigits(
      seriesNum, lotNum, flagsOn, diff.slidersUseFlags
    );

    return {
      seed: seed >>> 0,
      difficulty: diff,
      seriesNum,
      lotNum,
      modelLot,
      serOn,
      parOn,
      usbOn,
      netOn,
      featureMask,
      features,
      barcodeBits,
      patch: patchConfig,
      simonGlyphId,
      simonSequence,
      safeSteps,
      morse: morseConfig,
      stroopRounds,
      voicePin,
      labyrinth: {
        boardId,
        baseHole: labBaseHole,
      },
      sliderDigits,
    };
  }

  BombSim.pinName = pinName;
  BombSim.sameBridge = sameBridge;
  BombSim.generateBombConfig = generateBombConfig;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
