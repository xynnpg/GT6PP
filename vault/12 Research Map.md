---
title: GT6PP Research Map
tags:
  - gt6pp/research
created: 2026-11-28
updated: 2026-11-28
---
# Research map

The repository documents are the detailed source of truth. This map routes common questions.

## Repository root

`C:\Users\xynnp\Documents\Projects\GT6PP`

| Topic | Document |
|---|---|
| Build setup | `docs/BUILDING.md` |
| Runtime expectations | `docs/BOOT.md` |
| Component design | `docs/ARCHITECTURE.md` |
| Current research handoff | `docs/analysis/CONTINUE-HERE.md` |
| Tool policy | `docs/TOOLING.md` |
| Patch history | `docs/PATCHES.md` |
| Asset formats | `docs/ASSETS.md` |
| Milestones | `ROADMAP.md` |
| Current numbers | `progress.json` |

## Boot and runtime

- `docs/analysis/boot-chain.md`
- `docs/analysis/boot-project-handoff-fix.md`
- `docs/analysis/first-draw-audit.md`
- `docs/analysis/rsx-first-frame.md`
- `docs/analysis/rsx-first-draw-fix.md`
- `docs/analysis/lwcond-experiment.md`
- `docs/analysis/hle-nids.md`
- `docs/analysis/spin-triage.md`

## PFS and scripts

- `docs/analysis/pfs-script.md`
- `docs/analysis/pfs-decrypt-fix.md`
- `docs/analysis/pfs-cache-seeding.md`
- `docs/analysis/pfs-cache-write-fix.md`
- `docs/analysis/adch-parser-fix.md`
- `docs/analysis/adch-parser-check.md`
- `docs/analysis/jumptable-fix.md`

## SPU and SPURS

- `docs/analysis/spu-spurs.md`
- `docs/analysis/spu-jobs.md`
- `docs/analysis/spu-event-crash-fix.md`
- `docs/analysis/spu-event-crash-check.md`

## Rendering and assets

- `docs/analysis/legal-gpb-draw-fix.md`
- `docs/analysis/first-visible-ui-fix.md`
- `docs/analysis/d3d12-draw-readiness.md`
- `docs/analysis/pamf-intro-fix.md`
- `docs/analysis/pamf-hle-first-frame.md`
- `docs/analysis/movie-sequence-trace.md`

## Verification reports

Files ending in `-check.md` are audit reports and often distinguish claims from measured evidence. Prefer them over a matching implementation note when the two disagree.

## External research

- [Mabec GT6 PC launcher](https://github.com/Mabec-games/Gran-Turismo-6-PC) — external RPCS3 package for compatibility/oracle work.
- [GT Modding Hub](https://nenkai.github.io/gt-modding-hub/) — public file-format documentation.
- [RPCS3 wiki: Gran Turismo 6](https://wiki.rpcs3.net/index.php?title=Gran_Turismo_6) — emulator behavior and known regressions.
