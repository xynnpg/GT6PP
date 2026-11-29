---
title: GT6PP Troubleshooting
tags:
  - gt6pp/troubleshooting
created: 2026-11-28
updated: 2026-11-28
---
# Troubleshooting

## Before the ISO arrives

Check the expected missing-state signals:

```powershell
Test-Path PS3-Version\GT6-US-v1.00.iso
Test-Path work\bin\EMAIN.elf
Test-Path gt6\generated\ppu_recomp.h
Test-Path gt6\build\gt6.exe
```

Expected now: false, false, false, false. This is not a broken installation; game-derived inputs are absent.

## Toolchain checks

```powershell
python --version
python -m cmake --version
python -m ninja --version
python -c "import capstone,elftools,PIL,py7zr; print('ok')"
tools\renderdoc\RenderDoc_1.47_64\renderdoccmd.exe version
tools\pamftool\PAMFtool.exe --help
```

The compile environment does not ship prepackaged because the final executable is derived from the owner's binary.

## Common first-build failures

| Symptom | Check |
|---|---|
| Missing `gt6/generated/ppu_recomp.h` | Run the lift pipeline after decrypting `EMAIN.elf` |
| Missing `work/bin/EMAIN.elf` | Copy and decrypt `EMAIN.SELF` in place |
| `entry ... not in lifted function table` | Inspect OPD and function boundaries; regenerate the lift |
| Guest page fault | Enable `GT6_NO_FAULT_COMMIT=1`, verify VM translation |
| Missing HLE NID | Identify library/NID and implement the correct handler |
| Stuck in `sys_cond_wait` | Trace signaller, callback registration, and initialization order |
| `GT.VOL` open failure | Check `PS3_FSLOG=1` and the `/dev_bdvd` mapping |
| Volume read as garbage | Verify title ID/version and do not assume PKG layout |
| Black frame | Compare flip/present, draw count, draw calls, shader and texture state |
| Build cannot find Clang | Use `scripts/build-gt6.ps1`; it discovers the portable toolchain |

## Useful environment variables

```powershell
$env:PS3_HEADLESS = "1"
$env:PS3_VERBOSE = "0"
$env:GT6_MAINSTACK = "30"
$env:GT6_THREADS = "1"
$env:GT6_NO_PRESENT = "1"
$env:GT6_NO_FAULT_COMMIT = "1"
$env:PS3_FSLOG = "1"
$env:PS3_HLE_UNRESOLVED = "1"
$env:PS3_CALLTRACE = "200"
```

Use one deep trace at a time because the logs become large and timing-sensitive.

## RPCS3 archive extraction

`py7zr` cannot decode RPCS3's BCJ2-compressed 7z archive. The verified path is:

```powershell
tools\7zr.exe x -y -otools\RPCS3 <rpcs3-archive.7z>
```

## Candidate patch drift

For the locally staged PR #4 patch:

```powershell
git -C third_party\ps3recomp apply --reverse --check work\vendor\ps3recomp-v0.19.0-gt6-eu-all.patch
```

Exit code 0 means the candidate patch is present. A failure means the runtime tree has drifted or the patch was removed.

## Evidence rule

For each boot report, record:

- Git commit and runtime patch identity.
- Exact game title ID/version.
- Command and environment variables.
- Last guest function or HLE call.
- First fatal error or the visible gate reached.
- Log and capture locations, without committing game-derived data.
