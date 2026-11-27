# BDAGHASH Mobile Work Scheduler V1

**Status:** engineering design proposal; not implemented or benchmarked.
**Depends on:** `BDAGHASH_MOBILE_PROFILE_V1.md`.
**Scope:** mobile-side scheduling only. This document does not select or define the BDAGHASH proof-of-work algorithm.

## 1. Goals

- Make Lite the default mobile mining mode.
- Bound each unit of mining work so the client can yield promptly.
- Adapt the amount of attempted work to user limits, available execution time, battery state, and operating-system thermal/background signals.
- Keep proof verification and reward eligibility deterministic and independent of device model.
- Never bypass Android or iOS power, thermal, or background-execution policies.

## 2. Separation of responsibilities

The implementation should separate these interfaces:

1. **Work engine:** consumes a canonical challenge and produces candidate work/proof data. It must not decide rewards or validator votes.
2. **Scheduler:** decides whether and how long the work engine may run, using a bounded work slice.
3. **Device policy adapter:** reports battery, thermal, low-power, foreground/background, and OS execution state where available.
4. **Proof verifier:** validates a submitted proof against consensus-defined rules. Verification must not trust scheduler-reported effort.
5. **UI/control layer:** displays mode, status, resource limits, pause reason, and immediate stop control.

No platform-specific telemetry may enter consensus validation or change the validity of a proof.

## 3. Bounded work slices

The work engine must expose a cooperative operation that:
- accepts a fixed, canonical challenge and a bounded work budget;
- performs only that bounded amount of work;
- checks cancellation/yield requests at documented safe points;
- returns one of: candidate proof, budget exhausted, cancelled, or error;
- does not report incomplete work as a valid proof.

The scheduler should use short slices and measure their duration. It must yield between slices to allow the operating system and other applications to run. The final slice size and maximum uninterrupted execution time must be selected through device benchmarks, not guessed in protocol constants.

## 4. Scheduling policy

For every slice, the scheduler evaluates:
- explicit user mining enable/stop state;
- selected mode (Lite by default);
- battery level and user-configured minimum;
- operating-system low-power state;
- thermal state and OS thermal warnings;
- whether background execution is currently permitted;
- recent measured CPU and memory use;
- whether the current challenge/epoch is still valid.

Policy:
- If any hard stop condition is active, do not start a slice and cancel/yield an active slice at its next safe point.
- If the OS suspends or restricts background work, stop promptly and persist only non-consensus local progress metadata.
- If resource use approaches a configured budget, shorten future slices or insert longer idle intervals.
- If resource limits cannot be respected, pause mining rather than exceeding them.
- Resume only after all pause conditions clear and user intent remains enabled.

## 5. Determinism and consensus boundary

- The challenge encoding, proof format, hash domains, target comparison, and duplicate/replay rules belong to the consensus specification and must be identical across device classes.
- Scheduler timing, CPU percentage, battery percentage, temperature, device model, and local work-rate estimates are never proof inputs.
- Device performance may affect how many attempts a device can make, but must not change proof validity.
- Any reward fairness policy based on participation classes must be separately specified, deterministic, Sybil-resistant, and reviewed before implementation. Do not add device-class reward multipliers in this scheduler.

## 6. Local state and interruption

- A stop, crash, OS suspension, or process restart must not turn a partial attempt into a completed proof.
- Challenge identifiers and epoch validity must be rechecked before submission.
- Local scheduler state is advisory only; consensus nodes independently validate every proof.
- The client must expose a clear manual stop action and a visible paused state with a reason.

## 7. Required tests

Build a deterministic fake device-policy adapter and fake clock so scheduler tests do not depend on real hardware. Cover:
1. Lite is selected by default.
2. User stop prevents new slices and cancels active work at a safe point.
3. Battery threshold pauses mining.
4. Thermal warning pauses mining.
5. Low-power mode follows the configured policy.
6. Background restriction prevents continued work.
7. Resource-budget pressure reduces duty cycle or pauses.
8. Stale challenge is never submitted.
9. Interrupted work is never accepted as a proof.
10. Resume occurs only when all conditions clear and user intent remains enabled.
11. Scheduler telemetry never changes proof verification results.

Then run separate physical-device benchmarks defined by the Mobile Profile V1. Simulator tests alone cannot establish battery or thermal performance.

## 8. Implementation gate

Do not implement a production work engine until the project has selected and reviewed the BDAGHASH construction, canonical challenge/proof encoding, cryptographic hash, target/difficulty rules, and test vectors. The scheduler may be prototyped against a fake work engine first.

Do not claim mobile mining is operational until the real work engine, scheduler, Android/iOS adapters, automated tests, and physical-device benchmarks have all passed review.
