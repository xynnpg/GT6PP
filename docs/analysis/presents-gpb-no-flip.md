# Presents GPB reached, but no flip: the frame is black because nothing is presented

**Date:** 2026-11-28
**Target:** GT6 US `BCUS98296` v1.00, `work/bin/EMAIN.elf`, `gt6/build/gt6.exe`
built from a fresh checkout after restoring the generated SPU tree.
**Runs:** `scripts/verify-real-frame.ps1` (2 x 180 s, `GT6_PFS_TRACE=1`,
logs `work/real_verify_{1,2}.{out,err}`) and one 120 s `GT6_THREADS=1` run
(`work/diag_threads.{out,err}`, `RSX_CAP=1:16:1`). Both trials gave identical
counts.

> **Update 2026-11-29:** the missing flip was traced to two bugs: the title's
> memset called three alternative entry points that were not lifted, and PPU
> fibers ran with their creator's thread id, so the display's owner check
> failed and the display was never serviced. See
> [fiber-thread-identity.md](fiber-thread-identity.md).

## Verdict

| Question | Finding |
|---|---|
| Does the boot project load? | **Yes.** `'/projects/gt6/boot/boot.mproject'` loads (err line 35,474), then `boot.adc` (`K/LH`). |
| Do `K/IE` and `K/WD` load? | **Yes.** `BootProject.gpb` is served as plaintext (14,592 bytes, line 89,988) and `PresentsRootSCEA.gpb` (1,760,256 bytes, line 161,792) is read to the last byte. |
| Did the menu pump drive the boot project? | **No.** Its first call (line 161,805) already sees `state=4` (`flag4C=1 load4D=1`); states 1..3 and the `.mproject` load ran before the pump was ever called. |
| Does boot continue afterwards? | Yes: `dialog`, `ui_kit` and `setting` projects load, the `APP_CACHE/tmp_*_work.dat` files fall back to `/dev_hdd1/cache`, and SPURS jobs keep returning (`dispatch HIT` / `RETURNED rc=0`). |
| Why is the frame black? | **The guest never requests a flip.** The only flip-related GCM calls are `SetFlipMode(2)`, `SetFlipMode(1)` and `SetFlipHandler(0x014E4848)`. There are 0 draws, 0 `CLEAR_SURFACE`, and `RSX_CAP` (both `1:4:60` and `1:16:1`) writes no frame. |
| Is the legal texture path the blocker? | Not yet. `patches/gt6-legal-gpb-draw-fix.patch` handles the textured no-VP draw, but no draw of any kind reaches the backend. |

No `/image/boot/...` lookup is logged. That does not prove `PresentsRoot.changeImage`
never ran: the plates are embedded in the GPB and may not produce a file open.

## Restored inputs (fresh checkout)

| Input | Source | Check |
|---|---|---|
| 4 embedded SPU ELFs, ids 1..4 | `extract_spu_images.py` + `build_spu_workloads.py --images` | 108 / 159 / 396 / 626 functions; registry identical to the committed file |
| WWS PM, id 5 | existing `pm_wwsjob` lift | 190 functions plus the `0x3FEC0` indirect stub |
| 15 SPURS jobs, ids 6..20 | `tools/gt6_extract_spu_jobs.py` (EMAIN.elf `0x1274F80..0x13EFDA0`) + `lift-spu-jobs.ps1` | 15/15 fingerprints; 6,562 functions; registry identical |
| `work/gt6_vol` | `GTToolsSharp unpack` | 32,591 files; `VER_INFO` present |
| `work/gt6_volume_entries.txt` | `GTToolsSharp listfiles` (the `unpack -l` log has no per-file lines) | 32,591 entries |
| `work/gt6_pfs_keymap.tsv` | `tools/patches/gt6_pfs_make_keymap.py --vol <disc GT.VOL> --verify` | `K/WO` ciphertext magic `0x397AD60E` at the computed offset |
| boot PFS slices | `tools/gt6_seed_pfs_cache.py --boot-set --vol <disc GT.VOL>` | 16 slices written and `--verify` OK |

## Lead: long lwmutex hold (not proven to be the cause)

`GT6_THREADS=1` sampled every PPU thread 60 times in 120 s. tid 30 (`MEfYS`,
pc `0x007F9F14`) was in `sys_lwmutex_lock` in 55 of 60 snapshots, blocked on
lwmutex `0x016A8D08` owned by tid 1 (`MpAnk`) (`[LWM-BLOCK]` line 15,914).
tid 1 is not frozen: its in-flight call keeps changing between
`sys_lwmutex_create/destroy` and `sys_lwcond_create/destroy/wait`, with the
sampled pc fixed at `0x00F543AC`. That is a long lock hold, not a measured
deadlock, and no link to the missing flip has been shown.

## Next

1. Identify the thread that should call `_cellGcmSetFlipCommand` (or write the
   flip into the FIFO) and what it waits on. `GCM_DRAINDBG` shows whether the
   command-buffer put pointer moves at all.
2. Name lwmutex `0x016A8D08` and the work tid 1 does under it at `0x00F543AC`;
   check whether the flip path ever needs that lock.
3. Once flips and draws appear, apply `patches/gt6-legal-gpb-draw-fix.patch`
   and rerun `scripts/verify-real-frame.ps1`.
