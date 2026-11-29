#!/usr/bin/env bash
# setup-vm.sh — one-time NS-3 environment setup for the Smart City project.
#
# Creates an INDEPENDENT NS-3 install, copies this repo's routing modules and
# scenario script into it, and builds. Run from inside the cloned repo:
#
#   ./setup-vm.sh
#
# Re-run any time after `git pull` to re-sync modules/scenario and rebuild.
#
# Overridable env vars:
#   NS3_VERSION  (default 3.48)                  -> downloads ns-<ver>.tar.bz2
#   NS3_DIR      (default ~/ns-<ver>-smartcity)  -> where NS-3 is unpacked
#   JOBS         (default nproc)                 -> parallel build jobs
set -euo pipefail

NS3_VERSION="${NS3_VERSION:-3.48}"
NS3_DIR="${NS3_DIR:-$HOME/ns-${NS3_VERSION}-smartcity}"
JOBS="${JOBS:-$(nproc)}"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "== Smart City NS-3 setup =="
echo "NS3_VERSION = $NS3_VERSION"
echo "NS3_DIR     = $NS3_DIR"
echo "PROJECT_DIR = $PROJECT_DIR"
echo "JOBS        = $JOBS"

# --- Preflight: ns-3.46+ needs C++23-capable compiler, 3.48 needs CMake >= 3.25
need() { command -v "$1" >/dev/null 2>&1 || { echo "ERROR: '$1' not found. Install prerequisites first (see README)." >&2; exit 1; }; }
need cmake; need g++; need python3; need curl; need tar

ver_ge() { [ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -n1)" = "$2" ]; }
CMAKE_V="$(cmake --version | head -n1 | awk '{print $3}')"
GCC_V="$(g++ -dumpversion)"
echo "cmake $CMAKE_V, g++ $GCC_V"
ver_ge "$CMAKE_V" "3.25" || { echo "ERROR: ns-3.48 needs CMake >= 3.25 (found $CMAKE_V). Use Ubuntu 24.04 or install a newer CMake." >&2; exit 1; }
ver_ge "${GCC_V%%.*}.0" "11.0" || { echo "ERROR: ns-3.48 needs GCC >= 11 (found $GCC_V)." >&2; exit 1; }

# --- Download & unpack
if [ ! -d "$NS3_DIR" ]; then
    echo "-- Downloading ns-${NS3_VERSION}.tar.bz2 --"
    TMP="$(mktemp -d)"
    curl -fL -o "$TMP/ns3.tar.bz2" "https://www.nsnam.org/releases/ns-${NS3_VERSION}.tar.bz2"
    tar -xjf "$TMP/ns3.tar.bz2" -C "$TMP"
    mv "$TMP/ns-${NS3_VERSION}" "$NS3_DIR"
    rm -rf "$TMP"
fi
[ -x "$NS3_DIR/ns3" ] || { echo "ERROR: $NS3_DIR/ns3 not found after extraction" >&2; exit 1; }

# --- Sync project sources
echo "-- Syncing qsqmaodv + pmaodv modules into $NS3_DIR/src --"
rm -rf "$NS3_DIR/src/qsqmaodv" "$NS3_DIR/src/pmaodv"
cp -r "$PROJECT_DIR/src/qsqmaodv" "$NS3_DIR/src/qsqmaodv"
cp -r "$PROJECT_DIR/src/pmaodv" "$NS3_DIR/src/pmaodv"

echo "-- Syncing scratch/smart-city-sim.cc --"
cp "$PROJECT_DIR/scratch/smart-city-sim.cc" "$NS3_DIR/scratch/smart-city-sim.cc"

echo ""
echo ">>> NOTE: src/pmaodv is a PLACEHOLDER that aborts at runtime until the real"
echo ">>> PMAODV source is copied into $PROJECT_DIR/src/pmaodv/ and re-synced."
echo ""

cd "$NS3_DIR"
./ns3 configure --build-profile=optimized --disable-examples --disable-tests
./ns3 build -j "$JOBS"

echo ""
echo "== Build complete. Smoke test: =="
echo "  cd $NS3_DIR"
echo "  ./ns3 run \"scratch/smart-city-sim --scenario=1 --protocol=AODV --seed=1 --simTime=30\""
