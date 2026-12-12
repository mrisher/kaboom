// ============================================================================
// sim/core/puzzle_patch.js — Stage 1: Empty-Start FH206 2x6 Bus Patching
// Player inserts plain solid-core jumpers in exact sequence:
//   Step 1: Power Bus Shunt -> Step 2: Logic Bus Bypass -> (Step 3: 48V Discharge)
// Order matters! Plugging a wrong bridge or out-of-order bridge trips a strike.
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createPatchState(config) {
    return {
      solved: false,
      steps: config.patchSteps.map(s => ({ ...s })),
      stepIdx: 0,
      shuntEngaged: false,
      bypassEngaged: false,
    };
  }

  function updatePatchPuzzle(st, inp, out, active) {
    out.coreDisplay.shuntEngaged = st.shuntEngaged;
    out.coreDisplay.bypassEngaged = st.bypassEngaged;
    out.coreDisplay.patchStepCount = st.steps.length;
    out.coreDisplay.patchStepDone = st.stepIdx;

    if (!active || st.solved) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    // Evaluate newly inserted bridge
    if (inp.patchAdded) {
      const added = inp.patchAdded;
      const expected = st.steps[st.stepIdx];

      if (BombSim.sameBridge(added, expected)) {
        st.stepIdx++;
        if (st.stepIdx >= 1) st.shuntEngaged = true;
        if (st.stepIdx >= 2) st.bypassEngaged = true;
        out.coreDisplay.shuntEngaged = st.shuntEngaged;
        out.coreDisplay.bypassEngaged = st.bypassEngaged;
        out.coreDisplay.patchStepDone = st.stepIdx;

        out.eventLog.push(
          `PATCH ${expected.label} ENGAGED: ${BombSim.pinName(added.fromPin)}↔${BombSim.pinName(added.toPin)}`
        );

        if (st.stepIdx >= st.steps.length) {
          st.solved = true;
          out.eventLog.push('STAGE 1 COMPLETE -> Relay switching to Stage 2.');
          return { solvedNow: true, strike: false, softRelay: false };
        }
        return { solvedNow: false, strike: false, softRelay: true };
      } else {
        // Check if player jumped ahead to Step 2/3 before Step 1
        const outOfOrder = st.steps.slice(st.stepIdx + 1).some(s => BombSim.sameBridge(added, s));
        out.coreDisplay.faultText = outOfOrder ? 'INTERLOCK ORDER FAULT' : 'BUS SHORT DETECTED';
        out.eventLog.push(
          `PATCH STRIKE! Plugged ${BombSim.pinName(added.fromPin)}↔${BombSim.pinName(added.toPin)} ` +
          (outOfOrder ? '(out of order — shunt first!)' : `(expected ${BombSim.pinName(expected.fromPin)}↔${BombSim.pinName(expected.toPin)})`)
        );
        return { solvedNow: false, strike: true, softRelay: false };
      }
    }

    // If player pulls out an already-engaged shunt/bypass wire while still on Stage 1, roll back cleanly
    if (inp.patchRemoved && st.stepIdx > 0) {
      for (let i = 0; i < st.stepIdx; i++) {
        if (BombSim.sameBridge(inp.patchRemoved, st.steps[i])) {
          st.stepIdx = i;
          st.shuntEngaged = st.stepIdx >= 1;
          st.bypassEngaged = st.stepIdx >= 2;
          out.eventLog.push(`PATCH: Removed ${st.steps[i].label} bridge — bus reopened.`);
          break;
        }
      }
    }

    return { solvedNow: false, strike: false, softRelay: false };
  }

  BombSim.createPatchState = createPatchState;
  BombSim.updatePatchPuzzle = updatePatchPuzzle;

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = BombSim;
  }
})(typeof window !== 'undefined' ? window : globalThis);
