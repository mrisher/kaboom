// ============================================================================
// sim/core/puzzle_patch.js — Stage 1: Live Multimeter Probing (0xA / 0xB)
// Step 1: Plug Probe #1 -> CoreS3 oscilloscope reveals live bus reading!
// Step 2: Follow Leave/Pull rule (+ Errata 2 on SER+) and plug Shunt #2!
// ============================================================================
(function (root) {
  'use strict';

  const BombSim = (root.BombSim = root.BombSim || {});

  function createPatchState(config) {
    return {
      solved: false,
      cfg: config.patch,
      probed: false,         // True once Probe #1 has been plugged
      probePresent: false,   // True while Probe #1 is currently seated
    };
  }

  function updatePatchPuzzle(st, inp, out, active) {
    const p = st.cfg;

    out.coreDisplay.patchProbed = st.probed;
    out.coreDisplay.patchReadingId = st.probed ? p.readingId : -1;
    out.coreDisplay.patchReadingCode = st.probed ? p.readingCode : 'AWAITING PROBE';
    out.coreDisplay.patchProbePulled = st.probed && !st.probePresent;

    if (!active || st.solved) {
      return { solvedNow: false, strike: false, softRelay: false };
    }

    // Track if Probe #1 was removed
    if (inp.patchRemoved && BombSim.sameBridge(inp.patchRemoved, p.probeBridge)) {
      st.probePresent = false;
      if (st.probed && p.mustLeaveProbe) {
        // Pulled Probe #1 when rule required LEAVING it in!
        out.coreDisplay.faultText = 'PROBE DISCONNECTED';
        out.eventLog.push('PATCH STRIKE! Pulled Probe #1 when it must remain seated!');
        return { solvedNow: false, strike: true, softRelay: false };
      } else if (st.probed && !p.mustLeaveProbe) {
        out.eventLog.push('PATCH: Probe #1 safely pulled -> ready for Shunt #2.');
        return { solvedNow: false, strike: false, softRelay: true };
      }
    }

    // Evaluate newly plugged bridge
    if (inp.patchAdded) {
      const added = inp.patchAdded;

      // Phase A: Waiting for Probe #1 (or re-seating Probe #1 if it was accidentally pulled)
      if (!st.probed || (p.mustLeaveProbe && !st.probePresent)) {
        if (BombSim.sameBridge(added, p.probeBridge)) {
          st.probed = true;
          st.probePresent = true;
          out.coreDisplay.patchProbed = true;
          out.coreDisplay.patchReadingId = p.readingId;
          out.coreDisplay.patchReadingCode = p.readingCode;
          out.eventLog.push(`PROBE #1 CONNECTED (${BombSim.pinName(added.fromPin)}↔${BombSim.pinName(added.toPin)}) -> Scope: ${p.readingCode}`);
          return { solvedNow: false, strike: false, softRelay: true };
        } else {
          out.coreDisplay.faultText = 'INVALID PROBE CHANNEL';
          out.eventLog.push(
            `PATCH STRIKE! Wrong Probe #1 (${BombSim.pinName(added.fromPin)}↔${BombSim.pinName(added.toPin)}, expected ${BombSim.pinName(p.probeBridge.fromPin)}↔${BombSim.pinName(p.probeBridge.toPin)})`
          );
          return { solvedNow: false, strike: true, softRelay: false };
        }
      }

      // Phase B: Probed -> waiting for Shunt #2!
      if (!p.mustLeaveProbe && st.probePresent) {
        // Forgot to pull Probe #1 first!
        out.coreDisplay.faultText = 'PULL PROBE #1 FIRST';
        out.eventLog.push('PATCH STRIKE! Must PULL Probe #1 before plugging Shunt #2!');
        return { solvedNow: false, strike: true, softRelay: false };
      }

      if (BombSim.sameBridge(added, p.shuntBridge)) {
        st.solved = true;
        out.eventLog.push(`SHUNT #2 LOCKED (${BombSim.pinName(added.fromPin)}↔${BombSim.pinName(added.toPin)}) -> Stage 1 complete!`);
        return { solvedNow: true, strike: false, softRelay: false };
      } else {
        out.coreDisplay.faultText = 'BUS SHORT DETECTED';
        out.eventLog.push(
          `PATCH STRIKE! Wrong Shunt #2 (${BombSim.pinName(added.fromPin)}↔${BombSim.pinName(added.toPin)}, expected ${BombSim.pinName(p.shuntBridge.fromPin)}↔${BombSim.pinName(p.shuntBridge.toPin)})`
        );
        return { solvedNow: false, strike: true, softRelay: false };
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
