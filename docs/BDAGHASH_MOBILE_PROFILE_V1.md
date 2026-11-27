# BDAGHASH Mobile Profile V1 — Low-End Device Priority

**Status:** proposed engineering targets; not implemented, benchmarked, or approved as final protocol parameters.
**Priority:** low-end Android and iPhone support is a first-class BDAGHASH requirement.

## 1. Product requirement

BDAGHASH mobile participation must be usable on supported low-end phones without unacceptable heat, battery drain, memory pressure, or interference with normal phone use. The default mode is **Lite**. Mining is optional and must be easy to pause or stop.

A work proof remains independently verifiable by network nodes. Mobile resource limits must never weaken proof validation, monetary rules, or checkpoint finality.

## 2. Proposed Lite resource budgets

These are initial acceptance targets for prototyping, not measured guarantees. Measure incremental resource use attributable to the mining worker, separately from the wallet's baseline.

| Resource | Foreground Lite target | Background Lite target |
|---|---:|---:|
| Average CPU | <= 10% of one logical core over a 10-minute window | <= 5% of one logical core while the OS permits execution |
| Peak CPU | <= 25% of one logical core for no more than 10 seconds | No intentional bursts; yield immediately when background budget is constrained |
| Incremental resident memory | <= 48 MiB | <= 48 MiB |
| Battery drain | <= 2 percentage points per hour in the defined reference test | <= 1 percentage point per hour in the defined reference test |
| Thermal behavior | No sustained operation at a severe/critical thermal state | Pause promptly on OS thermal warning or background restriction |

Battery percentages are device-dependent and are only comparable when test device, battery health, screen state, network conditions, and workload are recorded. Publish raw energy or battery telemetry alongside percentages where the platform exposes reliable measurements.

If a target cannot be met on a supported device, reduce work rate or pause mining; do not silently exceed the budget.

## 3. Automatic pause and resume policy

The mobile client must:
- Pause on an operating-system severe/critical thermal indication, or earlier if device-specific testing shows unsafe temperature rise.
- Pause when the battery reaches the user's configured minimum threshold; provide a conservative default of 20%.
- Pause when the operating system suspends or restricts background execution. Never bypass OS scheduling, background-task, or power-management rules.
- Pause on low-power mode by default unless the user explicitly enables a compatible setting and the platform allows it.
- Resume only after thermal state and battery conditions recover, background execution is permitted, and the user has not manually stopped mining.
- Preserve safe state across app suspension and process restart; never treat an interrupted work attempt as a valid completed proof.

The user must be able to stop mining immediately. Show the current mode, whether mining is active or paused, the pause reason, and the configured limits.

## 4. Device test matrix

Before declaring Lite ready, test representative physical devices, including:
- Low-end Android device with limited RAM and an entry-level CPU.
- Mid-range Android device.
- Older supported iPhone and a current iPhone.
- At least one device with a degraded battery, where available and safe to test.

Record exact device model, OS version, battery health/capacity when available, ambient temperature, network type, screen state, test duration, and app build.

## 5. Required benchmark scenarios

For each device and mode, run repeatable tests covering:
1. 30-minute foreground Lite session.
2. 60-minute background Lite session, subject to OS background rules.
3. Low battery threshold reached during work.
4. Thermal warning and recovery.
5. Network loss and reconnection.
6. App suspension, force-stop, and process restart.
7. User stop action during active work.

Measure average and peak CPU, incremental RSS memory, battery percentage and energy where available, thermal status, pause latency, resume behavior, proof validity, and crash rate.

## 6. Acceptance gates

Lite cannot be marked ready until:
- All resource targets are met on the declared minimum supported device profile, or the profile and targets are transparently revised based on measured evidence.
- Thermal and battery pauses work reliably.
- Background behavior complies with Android and iOS platform policies.
- Work proofs remain deterministic, replay-resistant, and independently verifiable.
- No invalid or incomplete work is rewarded after interruption.
- Results and test scripts are reproducible and reviewed.

## 7. Important limitations

- These budgets are engineering targets, not measured performance claims.
- Background execution is controlled by Android and iOS; continuous background mining cannot be guaranteed.
- No zero-CPU, zero-battery, or universal-old-phone compatibility claim is permitted.
- A mobile mining client is not a validator and does not secure BFT finality merely by running BDAGHASH.
- The exact BDAGHASH algorithm, work target, and proof format remain unresolved in the consensus design.
