---
title: GT6PP Knowledge Base
aliases:
  - GT6PP
  - Gran Turismo 6 PC Recomp
tags:
  - gt6pp/home
  - project/active
created: 2026-11-28
updated: 2026-11-28
---
# GT6PP

GT6PP is a native Windows static recompilation of Gran Turismo 6. It is not RPCS3 and it is not a clean-room game rewrite. The game's PowerPC and SPU code is lifted into C++, then linked to a game-specific HLE runtime and D3D12 backend.

## Current state

| Item | State |
|---|---|
| Project path | `C:\Users\xynnp\Documents\Projects\GT6PP` |
| Branch | `main` |
| Phase | Early bring-up |
| Required disc | US retail `BCUS98296` v1.00 |
| Game input | Waiting for the owner-supplied ISO |
| Build toolchain | Installed and verified |
| Generated game code | Missing until the disc files are decrypted and lifted |
| Executable | Not built yet |

## Start here

- [[GT6PP/01 Project Status|Project status]]
- [[GT6PP/02 Architecture and Data Flow|Architecture and data flow]]
- [[GT6PP/03 Game Data Intake|Game data intake]]
- [[GT6PP/04 Local Toolchain|Installed toolchain]]
- [[GT6PP/05 Build and Run|Build and run pipeline]]
- [[GT6PP/06 Pull Requests and Contribution|Pull requests and contribution]]
- [[GT6PP/07 Skills and MCP|Skills and MCP readiness]]
- [[GT6PP/08 External References and Licensing|External references and licensing]]
- [[GT6PP/09 Troubleshooting|Troubleshooting]]
- [[GT6PP/10 Decisions|Decision log]]
- [[GT6PP/11 Session Log|Session log]]
- [[GT6PP/12 Research Map|Research document map]]

## Input contract

Place the legally owned ISO here:

```text
C:\Users\xynnp\Documents\Projects\GT6PP\PS3-Version\GT6-US-v1.00.iso
```

An extracted `PS3_GAME` tree is also valid. A PSN PKG is not the baseline input this project was developed against.

## Non-negotiable rules

- Game files, decrypted SELFs, generated recompiled code, keys, and volume extracts stay ignored by Git.
- The project repository contains code and documentation only.
- The ISO remains local and must not be uploaded into the Obsidian vault.
- Verify the title ID and game version before lifting.
- Preserve the owner's existing worktree and unrelated vault notes.

## Authoritative sources

- `progress.json` is the repository's progress source of truth.
- `README.md` and `docs/STATUS.md` describe the committed baseline.
- `docs/analysis/CONTINUE-HERE.md` contains the detailed current blocker history.
- This vault summarizes the state as of 2026-11-28; re-check the repository before treating a gate as current.
