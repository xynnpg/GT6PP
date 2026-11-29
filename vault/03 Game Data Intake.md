---
title: Game Data Intake
tags:
  - gt6pp/input
  - gt6pp/iso
  - gt6pp/legal
created: 2026-11-28
updated: 2026-11-28
---
# Game data intake

## Required source

Use a legally owned copy of the North American retail disc:

- Title: Gran Turismo 6
- Title ID: `BCUS98296`
- Version: 1.00
- Accepted form: clean ISO or extracted `PS3_GAME` tree
- Baseline-unfriendly form: PSN PKG or update/PDIPFS package

## Preferred local path

```text
C:\Users\xynnp\Documents\Projects\GT6PP\PS3-Version\GT6-US-v1.00.iso
```

The `PS3-Version/` folder and common image extensions are ignored by Git. The ISO must remain local and must not be added to the Obsidian vault.

## Files that matter

```text
PS3_GAME\
  PARAM.SFO
  USRDIR\
    EBOOT.BIN
    EMAIN.SELF
    GT.VOL
```

The documentation expects:

- `EBOOT.elf`: 143,064 bytes.
- `EMAIN.elf`: 22,371,400 bytes.
- First four decrypted bytes of each ELF: `7F 45 4C 46`.
- `GT.VOL`: approximately 15.4 GB.
- Extracting the complete volume produces about 25.1 GB and is optional for runtime.

## Intake sequence

1. Confirm the ISO is mounted or extracted without modification.
2. Read `PARAM.SFO` and verify `BCUS98296` and app version 1.00.
3. Copy the disc tree to `PS3-Version\Gran Turismo 6 (USA) (En,Ja,Fr)\PS3_GAME`.
4. Copy `EBOOT.BIN` and `EMAIN.SELF` to `work\bin`, leaving the source disc files untouched.
5. Run RPCS3's offline decrypt mode on the copies.
6. Verify ELF magic and sizes.
7. Run the PPU loader to produce the function/import analysis.
8. Lift only executable addresses below the documented code end.
9. Generate the HLE NID table if needed.
10. Build and run the native executable.

## Safety

- Do not modify the source ISO or original disc tree in place.
- Do not commit decrypted executables, volume data, keys, or generated translation units.
- A PKG may be useful later for a separately owned official update, but it does not replace the v1.00 disc baseline.
