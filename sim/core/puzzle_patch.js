// ============================================================================
// sim/core/puzzle_patch.js — Step 3: FH206 2x6 Patchboard Puzzle
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createPatchState(config) {
    return {
      solved: false,
      rule: config.patchRule,
      initialWires: config.initialPatchWires.map(w => ({ ...w })),
    };
  }

  function wireMatchesTarget(w, pinA, pinB) {
    return (w.fromPin === pinA && w.toPin === pinB) ||
           (w.fromPin === pinB && w.toPin === pinA);
  }

  function updatePatchPuzzle(st, inp, out) {
    if (st.solved || !inp.patchChanged) return { solvedNow: false, strike: false };

    const rule = st.rule;
    const wires = inp.patchWires;

    // Check if any OTHER wire (non-target wire) was disturbed from its initial position
    for (let i = 0; i < st.initialWires.length; i++) {
      const initW = st.initialWires[i];
      if (initW.colorId === rule.wireColorId) continue;
      const curW = wires.find(w => w.colorId === initW.colorId);
      if (!curW || !wireMatchesTarget(curW, initW.fromPin, initW.toPin)) {
        out.eventLog.push(`PATCH STRIKE! Wrong wire disturbed (${BombSim.WIRE_COLORS[initW.colorId].name})`);
        return { solvedNow: false, strike: true };
      }
    }

    const targetW = wires.find(w => w.colorId === rule.wireColorId);
    if (!targetW) return { solvedNow: false, strike: false };

    if (rule.action === 'PULL') {
      if (targetW.fromPin === -1 && targetW.toPin === -1) {
        st.solved = true;
        out.eventLog.push(`PATCH SOLVED! (${rule.summary})`);
        return { solvedNow: true, strike: false };
      }
    } else if (rule.action === 'REPATCH') {
      // Allow unplugging temporarily without striking; evaluate once plugged into two sockets
      if (targetW.fromPin >= 0 && targetW.toPin >= 0) {
        const initW = st.initialWires.find(w => w.colorId === rule.wireColorId);
        if (wireMatchesTarget(targetW, rule.targetA, rule.targetB)) {
          st.solved = true;
          out.eventLog.push(`PATCH SOLVED! (${rule.summary})`);
          return { solvedNow: true, strike: false };
        } else if (!wireMatchesTarget(targetW, initW.fromPin, initW.toPin)) {
          out.eventLog.push(
            `PATCH STRIKE! Re-patched to ${BombSim.pinName(targetW.fromPin)}-${BombSim.pinName(targetW.toPin)} instead of ${BombSim.pinName(rule.targetA)}-${BombSim.pinName(rule.targetB)}`
          );
          return { solvedNow: false, strike: true };
        }
      }
    }

    return { solvedNow: false, strike: false };
  }

  BombSim.createPatchState = createPatchState;
  BombSim.updatePatchPuzzle = updatePatchPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
