---
title: GT6PP Decision Log
tags:
  - gt6pp/decision
created: 2026-11-28
updated: 2026-11-28
---
# Decision log

## D-001: Use a disc image or extracted disc tree

Status: accepted.

Use a clean US `BCUS98296` v1.00 ISO or extracted `PS3_GAME` tree. PKG is not the baseline source because the port's loader and file layout are documented against the disc release.

## D-002: Keep game data outside Git

Status: accepted.

The ISO, decrypted SELFs, keys, `GT.VOL`, generated recompiled translation units, captures, and build binaries remain local and ignored.

## D-003: Keep `main` clean while reviewing PR #4

Status: accepted for this setup.

The PR #4 candidate runtime patch is applied only in the ignored local `third_party` checkout. No unmerged project source was committed or merged into `main`.

## D-004: Pin ps3recomp to v0.19.0 locally

Status: accepted as a local reproducibility improvement.

The checkout is at `ae92407`. The open PR proposes making this the repository default. Until merged, treat the pin and patch as candidate configuration.

## D-005: Reference Mabec as a separate oracle

Status: accepted.

Use the GPL launcher/RPCS3 build as an external comparison and fallback if useful. Do not copy its code into GT6PP.

## D-006: Credit the contributor once

Status: accepted recommendation.

Add `napfkuchen1` as one contributor after #3 or #4 is accepted. Do not add two entries for stacked PRs.

## D-007: Install optional analysis tools separately

Status: accepted.

Ghidra, RenderDoc, FFmpeg, PAMFtool, RPCS3, and the Mabec reference remain separate tools under ignored folders. They are dependencies for analysis, not code imported into the port.
