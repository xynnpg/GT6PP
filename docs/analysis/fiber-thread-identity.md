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
| Attempted fix | `cellFiberPpuRunFibers` was changed to install the **scheduling thread's** `r13` and `thread_id` into the fiber's context before every resume. **Measured to regress the boot**: with it, the boot project loads but stops before `PresentsRootSCEA.gpb` and the menu state machine is not reached within 70 s. The change was **reverted** and the patch removed; the pre-fix boot state (PresentsRoot served, state machine running) is restored and verified. |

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

With the change (90 s run): boot project loads, `unresolved indirect call` is
**0**, no crash, still **0 flips / 0 draws / no frame**, and the boot no longer
reaches `PresentsRootSCEA.gpb` or the menu state machine. A follow-up 70 s run
with the indirect-call gate armed from 25-65 s produced no owner-check
histogram at all, consistent with the boot stalling earlier.

After reverting the change (90 s run): `PresentsRootSCEA.gpb` is served again,
four menu-pump lines appear, and `dialog`, `ui_kit` and `setting` load — the
same state as before the experiment. The owner-check mechanism above is still
the leading explanation for the missing display service, but the fix must be
narrower than replacing the fiber's whole `r13`: the boot script's per-thread
state lives in that TLS block. A targeted alternative is to make
`sys_ppu_thread_get_id` read the context's `thread_id` instead of the cached
TLS word (or to refresh only that one TLS slot when a fiber is resumed).
