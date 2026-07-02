#!/usr/bin/env bash
# setup-vm.sh — one-time NS-3 environment setup for the Smart City project.
#
# Creates an INDEPENDENT NS-3 install (separate from any other NS-3 tree you
# already have on this VM), copies this repo's routing modules and scenario
# script into it, and builds. Run from inside the cloned smart-city repo:
#
#   ./setup-vm.sh
#
# Re-run any time after `git pull` to re-sync the modules/scenario and rebuild.
set -euo pipefail

NS3_VERSION="${NS3_VERSION:-ns-3.40}"
NS3_ROOT="${NS3_ROOT:-$HOME/ns-allinone-3.40-smartcity}"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "== Smart City NS-3 setup =="
echo "NS3_VERSION = $NS3_VERSION"
echo "NS3_ROOT    = $NS3_ROOT"
echo "PROJECT_DIR = $PROJECT_DIR"

if [ ! -d "$NS3_ROOT" ]; then
    echo "-- Downloading $NS3_VERSION allinone tarball --"
    mkdir -p "$(dirname "$NS3_ROOT")"
    TARBALL="ns-allinone-${NS3_VERSION#ns-}.tar.bz2"
    ( cd "$(dirname "$NS3_ROOT")" && \
      curl -LO "https://www.nsnam.org/releases/${TARBALL}" && \
      tar xjf "$TARBALL" && \
      mv "ns-allinone-${NS3_VERSION#ns-}" "$(basename "$NS3_ROOT")" )
fi

NS3_INNER="$NS3_ROOT/$NS3_VERSION"
if [ ! -d "$NS3_INNER" ]; then
    echo "ERROR: expected $NS3_INNER to exist after extraction" >&2
    exit 1
fi

echo "-- Syncing qsqmaodv + pmaodv modules into $NS3_INNER/src --"
rm -rf "$NS3_INNER/src/qsqmaodv" "$NS3_INNER/src/pmaodv"
cp -r "$PROJECT_DIR/src/qsqmaodv" "$NS3_INNER/src/qsqmaodv"
cp -r "$PROJECT_DIR/src/pmaodv" "$NS3_INNER/src/pmaodv"

echo "-- Syncing scratch/smart-city-sim.cc --"
cp "$PROJECT_DIR/scratch/smart-city-sim.cc" "$NS3_INNER/scratch/smart-city-sim.cc"

echo ""
echo ">>> IMPORTANT: src/pmaodv is currently a PLACEHOLDER that aborts at runtime"
echo ">>> with NS_FATAL_ERROR. --protocol=PMAODV runs will not work until you"
echo ">>> replace $NS3_INNER/src/pmaodv with the real PMAODV module source —"
echo ">>> it is believed to still exist inside an existing NS-3 install on this"
echo ">>> VM (e.g. ~/ns-allinone-3.40/ns-3.40/src/pmaodv). Once found, copy it"
echo ">>> into $PROJECT_DIR/src/pmaodv/, commit it, and re-run this script."
echo ""

cd "$NS3_INNER"
./ns3 configure --build-profile=optimized --enable-examples --enable-tests
./ns3 build

echo ""
echo "== Build complete. Smoke test: =="
echo "  cd $NS3_INNER"
echo "  ./ns3 run \"scratch/smart-city-sim --scenario=1 --protocol=AODV --seed=1\""
