# Android 2 GB Device Benchmark — Candidate-0

**Status:** test procedure only. No physical Android device result has been collected.
**Purpose:** obtain an initial real-device measurement of the experimental BDAG-256 Candidate-0 C reference implementation.

## Scope and limitations

This procedure builds the existing OpenSSL EVP host-reference code inside Termux on Android. It is useful for an initial CPU, wall-time, and peak-RSS observation on a phone, but it is **not** an Android wallet integration, Android NDK production backend, controlled battery test, or proof of ASIC resistance. Termux/OpenSSL results must not be represented as app-level mining performance.

The benchmark constructs the complete 1,048,576-block table (32 MiB). Actual process memory will exceed 32 MiB because of the executable, OpenSSL, allocator, runtime, and operating system overhead.

## 1. Prepare the phone

Use a physical Android phone, preferably the 2 GB RAM reference device. Keep the phone cool, remove its case if needed, close other heavy apps, and record battery level and ambient conditions. Do not run while charging if measuring thermal behavior.

Install Termux from a trusted current distribution source. In Termux:

```sh
pkg update
pkg install git clang cmake make openssl time
```

## 2. Get and build the repository

```sh
git clone https://github.com/satoshi-nakamura-bdag/bitcoindag-ai.git
cd bitcoindag-ai
```

Run the supplied script:

```sh
chmod +x scripts/android_bdaghash_c0_bench.sh
RUNS=3 ./scripts/android_bdaghash_c0_bench.sh
```

The script records Android model/OS/ABI where available, OpenSSL version, memory snapshots, three full 32 MiB runs, and peak RSS when Termux's `time` utility exposes it.

## 3. What to send back

Copy the complete terminal output, especially for each run:
- `table memory` (must show 32.00 MiB)
- `wall time`
- `process CPU time`
- `construction throughput`
- `Maximum resident set size` from `time -v`, if available
- phone model, Android version, and ABI

Also report the battery percentage before and after, whether the phone became noticeably warm, and whether Android showed a thermal warning. A single short run cannot establish the proposed one-hour battery or thermal targets.

## 4. Safety and interpretation

- Stop if the phone becomes uncomfortably hot, the OS reports thermal stress, or the device becomes unstable.
- Do not disable Android battery/thermal protections or force background execution.
- This script runs a foreground benchmark only; it does not test background scheduling, pause/resume, or a wallet UI.
- Do not infer 2 GB device support from the 32 MiB table allocation alone. Peak RSS and repeated-run stability matter.
- The proposed Lite memory budget is incremental <=48 MiB; this test's process RSS is not automatically the same as incremental app memory.
- No consensus, security, or ASIC-resistance conclusion follows from performance measurements.
