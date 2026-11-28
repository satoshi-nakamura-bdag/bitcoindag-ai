#!/data/data/com.termux/files/usr/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build-android-termux}"
RUNS="${RUNS:-3}"

if ! command -v cmake >/dev/null 2>&1 || ! command -v clang >/dev/null 2>&1; then
  echo "Missing build tools. In Termux run: pkg install clang cmake make openssl"
  exit 2
fi

export PKG_CONFIG_PATH="${PREFIX:-/data/data/com.termux/files/usr}/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export CMAKE_PREFIX_PATH="${PREFIX:-/data/data/com.termux/files/usr}:${CMAKE_PREFIX_PATH:-}"

echo "=== Android device ==="
echo "date_utc=$(date -u +%FT%TZ)"
echo "kernel=$(uname -a)"
if command -v getprop >/dev/null 2>&1; then
  echo "manufacturer=$(getprop ro.product.manufacturer)"
  echo "model=$(getprop ro.product.model)"
  echo "android_release=$(getprop ro.build.version.release)"
  echo "sdk=$(getprop ro.build.version.sdk)"
  echo "abilist=$(getprop ro.product.cpu.abilist)"
fi
echo "=== Memory before build ==="
if command -v free >/dev/null 2>&1; then free -h; fi
echo "=== OpenSSL ==="
openssl version

cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release \
  -DOPENSSL_ROOT_DIR="${PREFIX:-/data/data/com.termux/files/usr}"
cmake --build "$BUILD_DIR" --target bdaghash-candidate0-bench --parallel 2

echo "=== Full 32 MiB runs: $RUNS ==="
i=1
while [ "$i" -le "$RUNS" ]; do
  echo "--- run $i/$RUNS ---"
  if [ -x /data/data/com.termux/files/usr/bin/time ]; then
    /data/data/com.termux/files/usr/bin/time -v "$BUILD_DIR/bdaghash-candidate0-bench" --full
  else
    "$BUILD_DIR/bdaghash-candidate0-bench" --full
    echo "peak RSS unavailable: install the Termux time package for /usr/bin/time -v"
  fi
  i=$((i + 1))
done

echo "=== Memory after runs ==="
if command -v free >/dev/null 2>&1; then free -h; fi
if command -v dumpsys >/dev/null 2>&1; then
  echo "=== Battery snapshot (informational only) ==="
  dumpsys battery | grep -E 'level:|temperature:|status:|health:' || true
fi
echo "NOTE: Termux host measurement only; it is not an Android app integration or a controlled battery/thermal test."
