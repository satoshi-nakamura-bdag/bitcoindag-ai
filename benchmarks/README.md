# Candidate-0 benchmark

This is a host-reference benchmark for the experimental BDAG-256 Candidate-0
table builder. It is not a mobile-device benchmark and does not establish
battery use, thermal behavior, ASIC resistance, or consensus readiness.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target bdaghash-candidate0-bench
```

## Run

The default run uses 4,096 blocks (128 KiB) for a quick smoke measurement:

```sh
./build/bdaghash-candidate0-bench
```

Run an explicitly selected block count (up to 1,048,576):

```sh
./build/bdaghash-candidate0-bench 65536
```

Run the full research profile (1,048,576 blocks; 32 MiB table):

```sh
./build/bdaghash-candidate0-bench --full
```

The program reports allocated table size, wall-clock duration, process CPU
time, and table-construction throughput. Compare results only across clearly
recorded hardware, compiler, build type, OpenSSL version, and power/thermal
conditions. Repeat runs and report medians rather than relying on one sample.

## Mobile validation still required

The host reference backend uses OpenSSL EVP and is not an Android NDK or iOS
integration. Before making low-end mobile performance claims, build a platform
backend and measure on real devices, including at least a 2 GB RAM Android
phone. Record peak process memory, CPU time/utilization, elapsed time, battery
impact, device temperature, OS version, and whether the OS throttled or paused
the process. Do not infer battery or thermal results from this host benchmark.
