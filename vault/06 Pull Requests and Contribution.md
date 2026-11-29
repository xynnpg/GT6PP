---
title: GT6PP Pull Requests and Contribution
tags:
  - gt6pp/pull-request
  - gt6pp/contributors
created: 2026-11-28
updated: 2026-11-28
---
# Pull requests and contribution

## Contributor decision

`napfkuchen1` has two open PRs and deserves **one** contributor entry after the work is accepted or merged. The two PRs are not independent:

- PR #3: EU region check, GT.VOL extraction help, and reproducibility notes.
- PR #4: stacked on the first four commits of #3, plus EU boot work, runtime patch consolidation, setup tooling, input/music/fiber stubs, and capture tooling.

If #4 merges, close #3 as superseded. If #3 merges first, rebase #4 and remove the inherited commits.

Recommended entry:

```markdown
- **napfkuchen1 ([@napfkuchen1](https://github.com/napfkuchen1))** — EU-disc
  compatibility analysis, reproducible third-party setup, additional HLE
  stubs, and EU boot bring-up through the language-selection screen.
```

## PR #3

- State: open.
- Scope: 5 files, about 304 additions.
- Adds EU/US layout checks, GT.VOL extraction assistance, patch line-ending handling, and reproducibility findings.

## PR #4

- State: open, non-draft.
- Scope: 20 files, about 2,908 additions.
- Pins ps3recomp v0.19.0 at `ae92407`.
- Consolidates multiple runtime patches.
- Sets `g_ps3_guest_caller`.
- Adds music, networking, fiber, and keyboard stubs.
- Adds frame-capture tooling and EU boot documentation.
- Reports render output through the language-selection dialog.

## Independent verification

A fresh clone of PR #4 was tested under Windows PowerShell 5.1:

- `setup-third-party.ps1`: exit 0 on a clean clone.
- Pinned runtime commit: `ae92407bb1d899e3d32143e360fe6e6d4d8fa1b5`.
- Patch applied successfully.
- `setup-third-party.ps1 -Check`: exit 0 after setup.
- A second idempotent setup run: exit 0.

## Review concerns

- The reproduction instructions begin with `-Check`, which intentionally fails before the first setup. Run setup without `-Check` first.
- Function boundary lists and the manual `B5B260` cache-fill edit are still not fully automated.
- CodeRabbit's green status means review completion, not a successful native build or gameplay test.
- The runtime patch contains condition-variable, immediate-color, and attribute-handling changes that need follow-up verification.
- The local setup applies the PR #4 candidate patch, but no PR source changes were merged into `main`.

## Local policy

The maintainers should decide whether to merge the reproducibility changes separately from the riskier runtime changes. Keeping the pinned setup and backend fixes in separate reviewable commits would make regressions easier to bisect.
