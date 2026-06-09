# G1 V9-LD-StandBase baseline · MuJoCo sim2sim runtime

> **V10 active baseline follow-up (2026-06-09):** The active unified dual-chain
> baseline is `v10-standbase-2026-06-09`; `v9-ld-standbase-2026-06-05` is the rollback
> baseline. This MuJoCo runtime is unchanged from V9 and has been verified with both
> the Python LeggedDeploy and C++ `g1_ctrl` V10 chains. This documentation update was
> committed after the freeze; the published V10 tag remains immutable. V9-specific
> statements below apply only when replaying the rollback baseline.

This repo is the **MuJoCo sim2sim "假硬件"** part of a 3-repo G1 baseline pinned at tag
`v9-ld-standbase-2026-06-05`. It hosts the C++ runtime, the G1 29-DoF scene, the elastic
band / hoist logic, and the joystick handling. It is the **shared layer** that both the
Python deploy chain and the (future) C++ g1_ctrl deploy chain talk to via Unitree SDK / DDS.

## Companion repos (all pinned at the same tag)

| Repo | Role | URL |
|---|---|---|
| g1-baseline-mujoco | MuJoCo sim2sim runtime (this repo) | git@github.com:sortbot/g1-baseline-mujoco.git |
| g1-baseline-deploy-python | Python deploy + V9 policy.pt | git@github.com:sortbot/g1-baseline-deploy-python.git |
| g1-baseline-train | IsaacLab training task + V9 artifacts | git@github.com:sortbot/g1-baseline-train.git |

## What's V9-baseline-critical in this repo

| Path | Why it matters |
|---|---|
| `simulate/config.yaml` | `robot:g1`, `scene_29dof.xml`, `interface:lo` (sim2sim loopback), `enable_elastic_band:1`, `auto_lower_band:0` (manual via key 8) |
| `simulate/src/main.cc` | Stand keyframe initialization + key-9 soft release of elastic band + step-wise band decay |
| `simulate/src/param.h` | Elastic band parameter struct |
| `simulate/src/physics_joystick.h` | Xbox joystick handling (start → default pose, A → policy control, select → exit) |
| `simulate/src/unitree_sdk2_bridge.h` | SDK communication bridge |
| `unitree_robots/g1/scene_29dof.xml` | G1 model + `stand` keyframe used by main.cc init |
| `simulate_python/{config.py,unitree_sdk2py_bridge.py}` | Python bridge (used for some sim2sim flows, not Python LeggedDeploy) |

## Build (after cloning at the baseline tag)

```bash
cd simulate
mkdir -p build && cd build
cmake ..
make -j
```

## Run for V9 baseline replay

Terminal A (this repo):
```bash
cd simulate
./build/unitree_mujoco config.yaml
```

Terminal B (`g1-baseline-deploy-python` repo):
```bash
conda activate leggedlab_deploy
python deploy.py --net lo --config_path configs/g1.yaml
```

Hands-on test flow (xbox joystick + MuJoCo viewer keys 8/9): see
`g1-baseline-deploy-python/BASELINE.md` § "单次试验流程".

## Verified

2026-06-05: G1 stands + walks in MuJoCo sim2sim under V9 policy (sha256 6e194635...)
via Python LeggedDeploy chain. User confirmed by direct observation.

## Critical rules

1. **Do NOT run C++ g1_ctrl and Python LeggedDeploy simultaneously** — both publish to
   the same DDS motor-cmd topic, no locking, race will detonate the robot.
2. **Do NOT confuse `unitree_mujoco_v8diag_clean`** (a separate workspace) with this
   repo — that one's config.yaml is for go2.
3. **MuJoCo runtime is the shared layer** — changes to `main.cc`, `config.yaml`, or
   `scene_29dof.xml` affect BOTH deploy chains. Re-test both after any such change.
