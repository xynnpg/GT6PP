---
title: GT6PP Build and Run
tags:
  - gt6pp/build
  - gt6pp/runtime
created: 2026-11-28
updated: 2026-11-28
---
# Build and run

## Preconditions

The build requires game-derived files that are not in Git:

```text
work/bin/EMAIN.elf
gt6/generated/ppu_recomp.h
gt6/generated/ppu_recomp_*.cpp
gt6/src/gen/ppu_hle_nids.cpp
```

The repository already contains a generated HLE NID table, but the lift output must still be produced for the owner's exact game binary.

## Normal pipeline

1. Put the owned ISO at `PS3-Version\GT6-US-v1.00.iso`.
2. Mount and extract the `PS3_GAME` tree.
3. Copy `EBOOT.BIN` and `EMAIN.SELF` into `work\bin`.
4. Decrypt each copy with `tools\RPCS3\rpcs3.exe --decrypt`.
5. Run the documented PPU loader and build the corrected function-boundary list.
6. Run `scripts/relift-gt6.ps1` after its required analysis files exist.
7. Run `scripts/build-gt6.ps1`.
8. Run `gt6\build\gt6.exe work\bin\EMAIN.elf`.

## Existing commands

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-gt6.ps1
powershell -ExecutionPolicy Bypass -File scripts\relift-gt6.ps1
powershell -ExecutionPolicy Bypass -File scripts\run-gt6.ps1 -Seconds 20
powershell -ExecutionPolicy Bypass -File scripts\run-gt6.ps1 -Seconds 20 -Windowed
```

The build script sets the LLVM-MinGW path and invokes CMake/Ninja. It intentionally stops if the lift output is absent.

## Runtime controls

| Variable | Purpose |
|---|---|
| `PS3_HEADLESS=1` | No window; preserve the VM/FIFO timing |
| `PS3_VERBOSE=0` | Reduce logging when timing matters |
| `GT6_MAINSTACK=30` | Print the main guest thread location after 30 seconds |
| `GT6_THREADS=1` | Periodic thread-state reporting |
| `GT6_NO_PRESENT=1` | Disable the present thread |
| `GT6_NO_FAULT_COMMIT=1` | Make first guest fault fatal for diagnosis |
| `PS3_FSLOG=1` | Log guest-to-host VFS path translation |
| `RSX_CAP=...` | Capture selected D3D12 frames |

## Key facts

- Console output and the game framebuffer are separate.
- A black window is not always a crash; inspect the log and draw count.
- A clean entry but no guest calls usually means the lift table or compiler setup is incomplete.
- Do not chase a frame before confirming function entry, guest main, and `GT.VOL` open.
- A known stop in `sys_cond_wait` should be diagnosed through the signaller/callback path rather than bypassed with a permanent wait stub.
