---
title: GT6PP External References and Licensing
tags:
  - gt6pp/references
  - gt6pp/licensing
created: 2026-11-28
updated: 2026-11-28
---
# External references and licensing

## Mabec GT6 PC launcher

Repository: [Mabec-games/Gran-Turismo-6-PC](https://github.com/Mabec-games/Gran-Turismo-6-PC)

Evaluation:

- It is an RPCS3-based launcher and patched emulator package, not a static recompilation.
- It supports US `BCUS98296` and EU `BCES01893` discs.
- It owns useful knowledge about updates, graphics fixes, controllers, LAN, mods, and GT6-specific RPCS3 patches.
- It can serve as a **behavioral oracle** or fallback runner for the same owned ISO.
- Its launcher is GPL-3.0 and the bundled RPCS3 is GPL-2.0.

Boundary:

- Do not copy GPL launcher or emulator code into the MIT GT6PP source tree.
- Keep it as a separate executable/process if used for comparison.
- Derived observations, independently implemented behavior, and file-format facts should still be documented with sources.
- The local ignored reference checkout is under `tools/reference/Mabec-Gran-Turismo-6-PC`.

Useful observations from its documentation:

- RPCS3 ahead-of-time recompiles PPU/SPU code but still emulates RSX, OS services, memory, and timing.
- GT6 updates after 1.05 require write/read color-buffer handling for correct 3D output.
- US/EU update chains exist, but v1.00 disc is the GT6PP baseline.
- PSN/PKG forms are not equivalent to the baseline disc tree.

## Other references

- [ps3recomp](https://github.com/sp00nznet/ps3recomp): static recompilation toolkit and runtime.
- [GT5P](https://github.com/sp00nznet/GT5P): sibling reference port.
- [RPCS3](https://github.com/RPCS3/rpcs3): offline SELF decryptor and behavioral oracle.
- [GTToolsSharp](https://github.com/Nenkai/GTToolsSharp): GT.VOL and PDIPFS tooling.
- [Ghidra](https://github.com/NationalSecurityAgency/ghidra): reverse engineering.
- [RenderDoc](https://github.com/baldurk/renderdoc): D3D12 frame captures.
- [PAMFtool](https://github.com/ravenDS/PAMFtool): PAMF mux/demux, separate process.
- [GT Modding Hub](https://nenkai.github.io/gt-modding-hub/): public format documentation.

## Restricted sources

`docs/TOOLING.md` explicitly says not to use `third_party/PDTools` because its `AGENTS.md` prohibits AI/LLM use. It also identifies `Nenkai/GTAdhocToolchain` as a repository with its own restrictions and a vendored restricted subtree.

Do not clone, read, summarize, or derive code from a restricted source unless a future turn follows its actual instructions and the use is permitted.
