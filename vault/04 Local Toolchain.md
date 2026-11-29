---
title: GT6PP Local Toolchain
tags:
  - gt6pp/toolchain
  - gt6pp/build
created: 2026-11-28
updated: 2026-11-28
---
# Local toolchain

## Verified installation

All installed paths are relative to `C:\Users\xynnp\Documents\Projects\GT6PP`.

| Tool | Version / pin | Location | State |
|---|---|---|---|
| LLVM-MinGW UCRT x64 | 20261117, Clang 23.1.6 | `tools/llvm-mingw/llvm-mingw-20261117-ucrt-x86_64` | Verified |
| ps3recomp | v0.19.0, `ae92407bb1d899e3d32143e360fe6e6d4d8fa1b5` | `third_party/ps3recomp` | Verified |
| PR #4 runtime candidate patch | staged, unmerged | `work/vendor/ps3recomp-v0.19.0-gt6-eu-all.patch` | Applied to local checkout |
| GT5P reference | master, `65c75d6` | `third_party/GT5P` | Cloned |
| RPCS3 | v0.0.43 build 20664, `6ecaa560` | `tools/RPCS3/rpcs3.exe` | Verified |
| GTToolsSharp | 5.3.5 | `tools/GTToolsSharp/win-x64/GTToolsSharp.exe` | Verified |
| Ghidra Headless | 10.4 PUBLIC | `tools/ghidra_dl/ghidra_10.4_PUBLIC` | Verified |
| RenderDoc | 1.47 x64 | `tools/renderdoc/RenderDoc_1.47_64` | Verified |
| FFmpeg | 9.1 essentials | `tools/ffmpeg/ffmpeg-9.1-essentials_build` | Verified |
| PAMFtool | 1.6 | `tools/pamftool/PAMFtool.exe` | Verified |
| 7-Zip standalone | 7zr | `tools/7zr.exe` | Installed |

## Python and build tools

- Python: 3.11.15
- CMake: 4.4.4
- Ninja: 1.13.2
- Capstone: 5.0.7
- pyelftools: 0.33
- Pillow: 12.2.0
- py7zr: 1.1.4
- Java: Temurin OpenJDK 17.0.17

## Important version decision

The committed `main` documentation still refers to an older unpinned ps3recomp base. The local checkout instead uses the reproducible v0.19.0 pin and the canonical patch proposed in open PR #4. The patch is **not merged**. The vault and session log must call it a candidate until maintainers merge or reject PR #4.

## Current readiness

Ready:

- Native compiler and build tools.
- Runtime source and reference checkout.
- SELF decryptor.
- Volume extraction tooling.
- Reverse-engineering, capture, movie, and frame-analysis tools.
- Python analysis dependencies.
- Obsidian MCP.

Not ready:

- No ISO/disc tree yet.
- No decrypted `EMAIN.elf`.
- No `gt6/generated/ppu_recomp.h`.
- No native `gt6.exe`.

The optional tool set is intentionally installed as separate programs. GPL-licensed RPCS3, Mabec launcher, and PAMFtool code must not be copied into the MIT GT6PP source tree.
