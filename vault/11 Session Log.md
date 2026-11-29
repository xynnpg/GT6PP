---
title: GT6PP Session Log
tags:
  - gt6pp/session-log
created: 2026-11-28
updated: 2026-11-28
---
# Session log

## 2026-11-28 — environment and vault setup

Completed:

- Inspected GT6PP architecture, build docs, status, tooling, and patch history.
- Reviewed open PR #3 and PR #4.
- Verified the contributor decision: one credit after merge, because #4 stacks #3.
- Installed LLVM-MinGW 20261117 UCRT x64 with Clang 23.1.6.
- Cloned ps3recomp v0.19.0 at `ae92407`.
- Applied the PR #4 canonical runtime patch to the local ignored checkout.
- Cloned GT5P reference at `65c75d6`.
- Installed RPCS3 v0.0.43 build 20664.
- Installed GTToolsSharp 5.3.5.
- Installed 7-Zip standalone and py7zr.
- Installed Ghidra 10.4, RenderDoc 1.47, FFmpeg 9.1, and PAMFtool 1.6.
- Verified Capstone 5.0.7, pyelftools 0.33, Pillow 12.2.0, and py7zr 1.1.4.
- Cloned the Mabec launcher as an ignored GPL reference.
- Created this GT6PP knowledge base in the connected Obsidian vault.
- Kept the project Git worktree clean.

Known state:

- ISO not present.
- Game tree not present.
- Decrypted `EMAIN.elf` not present.
- Lift output not present.
- Native executable not built.
- Free space on C: about 113.9 GB after tool installation.

Next action:

1. Put the owned US ISO at `PS3-Version\GT6-US-v1.00.iso`.
2. Verify title ID and version.
3. Extract and decrypt the required game files.
4. Run the lift pipeline.
5. Build and perform the first bounded run.
