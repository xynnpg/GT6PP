---
title: GT6PP Architecture and Data Flow
tags:
  - gt6pp/architecture
  - gt6pp/pipeline
created: 2026-11-28
updated: 2026-11-28
---
# Architecture and data flow

## Layer map

| Layer | Responsibility |
|---|---|
| PPU lift | Translates guest PowerPC code into C++ translation units |
| SPU/SPURS | Runs lifted job images and the job-manager policies |
| HLE runtime | Reimplements PS3 OS libraries, threads, time, file I/O, and syscalls |
| VFS/PFS | Maps guest paths and serves the owner's original `GT.VOL` |
| RSX replay | Parses the guest's RSX command stream |
| D3D12 backend | Executes clear, draw, texture, shader, and present operations |
| Input/audio | Replaces firmware-facing controller, keyboard, and audio services |

## Execution sequence

```text
owner ISO / disc tree
        |
        +--> EBOOT.BIN  --decrypt--> EBOOT.elf
        +--> EMAIN.SELF --decrypt--> EMAIN.elf
        +--> GT.VOL ---------------------------+
        +--> PARAM.SFO -------------------------|
                                                |
EMAIN.elf -> PPU loader -> function boundary list -> lifter
                                                |
                                     gt6/generated/*.cpp
                                                |
                                        native gt6.exe
                                                |
                                  HLE + VFS + RSX -> D3D12
```

## Guest-to-host path mapping

The runtime maps guest disc paths to the local extracted game tree. Critical mappings include:

- `/dev_bdvd/PS3_GAME/USRDIR/` to the owner's `PS3_GAME\USRDIR`.
- `/dev_bdvd/PS3_GAME/` to the owner's `PS3_GAME`.
- `/dev_hdd0/game/BCUS98296/` to `work/gt6_hdd0/game/BCUS98296/`.

The worktree's `main.cpp` currently contains a hardcoded US game-root constant. PR #4 discusses EU compatibility but is not merged.

## Key repository entry points

- `gt6/src/main.cpp`: host process, VM setup, path mappings, window, main guest execution.
- `gt6/src/stubs.cpp`: game-specific HLE overrides and boot instrumentation.
- `gt6/src/gt6_present.cpp`: present thread and guest framebuffer path.
- `gt6/generated/`: discarded, game-derived lifted code.
- `third_party/ps3recomp/`: runtime, HLE libraries, lifters, and D3D12 backend.
- `tools/`: analysis, format, frame, patch, and cache tools.
- `scripts/`: build, relift, run, capture, and verification entry points.

## Design consequence

The port executes the game's own code and command stream. A visual fix should preferably be made in the HLE/backend where the guest behavior is implemented, rather than bypassing the game with fabricated assets or script results.
