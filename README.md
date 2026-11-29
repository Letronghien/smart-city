# Smart City Multi-Protocol Routing Simulation (NS-3)

NS-3 simulation project comparing 4 MANET/FANET routing protocols across 3
Smart City IoT scenarios, per `DacTa_NghienCuu_SmartCity.docx` (Phiên bản 3.0).

## Protocols compared

| Protocol   | Status | Notes |
|------------|--------|-------|
| AODV       | Ready — built into NS-3 (`ns3::aodv::RoutingProtocol`) | Baseline. |
| PMAODV     | **Placeholder — not runnable yet** | See [Outstanding: PMAODV source](#outstanding-pmaodv-source) below. |
| QMAODV     | Ready — `src/qsqmaodv` with `RewardW3=0` and all advanced mechanisms disabled | Shares the QS-QMAODV module (see below). |
| QS-QMAODV  | Ready — `src/qsqmaodv` with full cross-layer mechanisms enabled | Prior published work of the research group. |

QMAODV and QS-QMAODV are implemented as **one NS-3 module** (`src/qsqmaodv/`),
per the spec's explicit recommendation: QMAODV is simply that module
configured with `w3=0` and ACK-silence decay / adaptive w3 / trend-aware
epsilon all turned off. `scratch/smart-city-sim.cc` selects the right preset
via `--protocol=QMAODV|QSQMAODV`.

## Scenarios

| # | Name               | UAV | Sensor | Camera | Vehicle | Gateway | Speed (m/s) |
|---|---------------------|-----|--------|--------|---------|---------|-------------|
| 1 | Normal Monitoring   | 5   | 20     | 5      | 8       | 2       | 0–5         |
| 2 | Peak Hour           | 8   | 25     | 10     | 15      | 2       | 5–15        |
| 3 | Emergency Response  | 8   | 15     | 5      | 10      | 2       | 15–30       |

## Repository layout

```
src/qsqmaodv/      QMAODV + QS-QMAODV routing module (shared, preset-switched)
src/pmaodv/         PMAODV module — currently a placeholder, see below
scratch/smart-city-sim.cc   Main scenario runner (all 3 scenarios x 4 protocols)
scripts/            Batch-run / analysis helper scripts
docs/               Reference material (spec extracts, notes)
results/            CSV output lands here when run with a project-relative --csvFile
setup-vm.sh          One-time NS-3 environment setup + build, run on the VM
```

## VM prerequisites (NS-3.48)

ns-3.48 requires CMake >= 3.25 and a C++23-capable compiler (GCC >= 11, 13+
recommended). **Ubuntu 24.04 LTS** satisfies this out of the box; 22.04 does not
(CMake 3.22). Install:

```bash
sudo apt update
sudo apt install -y g++ cmake ninja-build python3 curl git bzip2 pkg-config
```

## Workflow

Code is authored locally (VS Code, Windows) and **built/run only on the
Ubuntu VM** that has NS-3 installed. There is no direct SSH access from the
authoring side to the VM, so the loop is:

1. Edit code locally → `git commit` → `git push` (this machine).
2. On the VM: `git pull`.
3. On the VM: `./setup-vm.sh` (first time, or after `src/`/`scratch/` changes)
   — this copies the modules and scenario into an independent NS-3 install at
   `~/ns-3.48-smartcity` and builds it.
4. On the VM: run scenarios, e.g.
   ```bash
   cd ~/ns-3.48-smartcity
   ./ns3 run "scratch/smart-city-sim --scenario=1 --protocol=AODV --seed=1 --csvFile=results/summary.csv"
   ```
5. Copy `results/*.csv` back for analysis (or point `--csvFile` at a shared
   path).

## Outstanding: PMAODV source

No PMAODV module source was found in any of the project's git repositories.
It is prior published work of the research group and is believed to still
exist inside an **existing** NS-3 install already on the VM (for example
`~/ns-allinone-3.40/ns-3.40/src/pmaodv`, as opposed to the fresh
`~/ns-3.48-smartcity` tree `setup-vm.sh` creates for this project).

Until it's located and copied into `src/pmaodv/` here, the placeholder module
aborts immediately with `NS_FATAL_ERROR` on construction — this is
intentional, so that no run can silently produce PMAODV-labeled results that
aren't actually from the real algorithm. `--protocol=PMAODV` runs will not
work until this is resolved.

To fix: find the real module on the VM, `cp -r` it over `src/pmaodv/` in this
repo, commit, push, and re-run `setup-vm.sh`.

## Metrics collected (per run, appended to CSV)

- PDR, end-to-end delay, throughput — per service type (sensor/camera/emergency)
- Routing overhead (NRL) — control-packet count/bytes, ports 654 (AODV) / 655 (qsqmaodv)
- Route Recovery Time (RRT) — mean/min/max/sample count, via a `TracedCallback`
  on `src/qsqmaodv`'s `RoutingProtocol` (first-RREQ-sent → first-RREP-received)
