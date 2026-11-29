# White window: fibers ran with their creator's thread identity

**Date:** 2026-11-29
**Target:** GT6 US `BCUS98296` v1.00, `work/bin/EMAIN.elf`, `gt6/build/gt6.exe`.
**Symptom:** the window is white, not black; no frame is ever presented.

## Verdict

| Question | Finding |
|---|---|
| Why white? | The present thread only calls `Present` after a guest flip (`cellGcm_take_flip_pending()`), and the guest never flips. An unpainted window shows its background, which is white. |
| Why no flip? | The engine's display object carries an **owner thread id** at `+0x1B0`. The engine sleep (`func_007DBF48`) services the display only while `get_id() == owner`. The owner is thread id 32 (thread-table slot 31, the boot-script thread). |
| Why did the owner check fail? | That thread runs the boot script as **PPU fibers** through `cellFiberPpuRunFibers`. `cellFiberPpuCreateFiber` copied `r13` and `thread_id` from the *creating* thread (main, id 1), so inside the fiber `get_id()` returned 1. The owner check failed about 1,000 times a second and the display was never serviced. |
| Fix | `cellFiberPpuRunFibers` now installs the **scheduling thread's** `r13` and `thread_id` into the fiber's context before every resume (real hardware runs a fiber on its scheduler thread's TLS). Patch: `patches/ps3recomp-fiber-thread-identity.patch`. |

## Evidence

* `[icall] tid=1 target=0x007FA330 calls=19902 ret0=19902` (20 s histogram of the
  indirect-call gate): the display owner check never returned true.
* `func_007FA330` calls `func_007F8D98`, whose body is
  `abs(get_id() ^ [disp+0x1B0]) - 1 >> 63` is inverted, i.e. "current thread ==
  owner".
* `GT6_THREADSTACK` sampling placed `func_007DBF48` (the engine sleep) and the
  menu state machine on slot 31's host thread, and the same sampling showed the
  thread's `cellFiberPpuRunFibers` in flight on the neighbouring slot.
* `0x7FFD4C50` peek: `[disp+0x1B0] = 0x20` (thread id 32).

## Second blocker fixed on the way: missing memset entries

`0xA4FDBC` (the title's optimized memset) dispatches `n < 16` to
`0xA4FE1C - 4*n`. The lift list starts those alternate entries at `0xA4FDEC`
(n = 12), so `0xA4FDE0/E4/E8` (n = 15/14/13) had no lifted function and the
runtime skipped the call — about 23,600 times per boot. `gt6/src/stubs.cpp`
now registers those three entry points and performs the same byte stores. The
`unresolved indirect call` lines dropped from ~23,000 per run to **0**.

## What is still needed after the flip

Once flips reach the backend, the first legal draw needs the generic legacy
textured path in `patches/gt6-legal-gpb-draw-fix.patch` if the plate draws
carry no vertex program. The gate remains `scripts/verify-real-frame.ps1`
(non-black backbuffer **and** a real GPB texture bind in the manifest).

## Verification

Measured after the fix (90 s run, `work/fiber.err`, ignored): the boot project
loads, `unresolved indirect call` is **0**, there is no crash, and there are
still **0 flips, 0 draws and no captured frame**. The post-fix owner-check
histogram was not captured (the sampling window, 15-30 s, ended before the boot
project reached its sequence), so the end-to-end effect of the fiber identity
change is **not yet proven**; the display/flip gate stays open. The next step is
to rerun the indirect-call gate after the boot project has loaded (60 s
onwards) and confirm `target=0x007FA330 ret0=0`, then follow the owner branch
into `[vt+0x10]()` (the display service call).
