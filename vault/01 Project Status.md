---
title: GT6PP Project Status
tags:
  - gt6pp/status
created: 2026-11-28
updated: 2026-11-28
---
# Project status

## Committed baseline

The repository reports **early bring-up**. Current progress values in `progress.json` are:

- System: **70.5%**
- Render: **32.3%**
- Current gate: resume the real manager's state-2 boot-project continuation, then observe K/IE and K/WD.
- Next milestone: render the first non-black legal frame.

## Verified gates

- Full `ADCH012` boot-script parse.
- Font and file-worker gate.
- UI and menu packages load.
- `MGOM.start("boot")` request.
- D3D12 clears and a visible present path.
- `GT.VOL` opens with the expected volume structure.
- PPU lift and SPU/SPURS dispatch have booted in the local historical research.

## Remaining high-level gates

1. K/IE `BootProject.gpb`.
2. K/WD `PresentsRootSCEA.gpb`.
3. A real GPB texture draw.
4. A non-black legal frame.

The committed baseline still describes the genuine frame as black. PR #4 reports later EU-disc progress to a language-select dialog, but that PR is **open and unmerged**. Do not mix its results into the baseline without labeling them as candidate work.

## Why the local environment cannot finish yet

The repository intentionally excludes:

- `EMAIN.elf`
- `EBOOT.elf`
- `GT.VOL`
- `gt6/generated/`
- `gt6/build/gt6.exe`

Those files are derived from the owner's game and must be produced locally. The ISO is the next required input.

## Definition of a successful first intake

- ISO or extracted disc tree is identified.
- `PARAM.SFO` reports `BCUS98296` and app version 1.00.
- `EBOOT.BIN`, `EMAIN.SELF`, `GT.VOL`, and `PARAM.SFO` are present.
- SELFs decrypt locally with RPCS3's offline decrypt command.
- The first four bytes of both ELF outputs are `7F 45 4C 46`.
- The expected decrypted sizes match the documented US build, or any difference is investigated before lifting.
