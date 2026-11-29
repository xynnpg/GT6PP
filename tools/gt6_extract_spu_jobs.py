#!/usr/bin/env python3
"""Extract GT6's raw SPURS job binaries from EMAIN.elf for lift-spu-jobs.ps1.

The 15 job images registered in `gt6/src/gen/spu_workloads_jobs.c` were first
captured at runtime with `SPU_DUMP_MISS`, but they are not built at runtime:
every one is stored verbatim in EMAIN.elf's read-only segment (file offsets
0x1274F80..0x13EFDA0). A fresh checkout can therefore rebuild
`work/spu_jobs/dump/` without a capture run.

Each job starts with the same job-CRT prologue: a four-word block, then
`xori $80, ...` and `br` at +0x10/+0x14. Every 16-byte-aligned offset in a
PT_LOAD segment that carries that pair is a candidate. A candidate is only
written when the runtime's own fingerprint (FNV-1a-64 with basis
1469598103934665603, see spu_workload_fingerprint) over exactly `size` bytes
equals a registry key, so the output is byte-identical to what
spu_workload_dispatch_job() hashes.

Usage:
    python tools/gt6_extract_spu_jobs.py
    python tools/gt6_extract_spu_jobs.py work/bin/EMAIN.elf --out work/spu_jobs/dump

Exit code 0 when every registry key was found, 1 otherwise.
"""

from __future__ import annotations

import argparse
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

FNV_BASIS = 1469598103934665603  # runtime basis (standard basis minus a digit)
FNV_PRIME = 1099511628211
MASK64 = (1 << 64) - 1

KEY_RE = re.compile(r"/\* ([0-9A-Fa-f]{16}), (\d+) bytes")


def registry_keys(path: Path) -> dict[int, int]:
    """Return {fingerprint: size} from the generated job registry comments."""
    keys = {int(fp, 16): int(size)
            for fp, size in KEY_RE.findall(path.read_text(encoding="utf-8"))}
    if not keys:
        raise ValueError(f"{path}: no '/* <FP>, <size> bytes' entries")
    return keys


def load_ranges(elf: bytes) -> list[tuple[int, int]]:
    """Return (file_offset, file_size) for every non-empty ELF64 BE PT_LOAD."""
    if elf[0:4] != b"\x7fELF" or elf[4] != 2 or elf[5] != 2:
        raise ValueError("not an ELF64 big-endian file")
    phoff = struct.unpack_from(">Q", elf, 0x20)[0]
    phentsize, phnum = struct.unpack_from(">HH", elf, 0x36)
    ranges = []
    for i in range(phnum):
        p_type, _flags, p_offset, _vaddr, _paddr, p_filesz = struct.unpack_from(
            ">IIQQQQ", elf, phoff + i * phentsize)
        if p_type == 1 and p_filesz:
            ranges.append((p_offset, p_filesz))
    return ranges


def is_job_prologue(elf: bytes, off: int) -> bool:
    w4, w5 = struct.unpack_from(">II", elf, off + 0x10)
    xori_r80 = (w4 >> 24) == 0x44 and (w4 & 0x7F) == 80
    br = (w5 >> 23) == 0x064
    return xori_r80 and br


def match_candidate(elf: bytes, off: int, end: int,
                    keys: dict[int, int]) -> list[tuple[int, int]]:
    """Return [(fingerprint, size)] for registry keys whose bytes start at off."""
    sizes = {size for size in keys.values() if off + size <= end}
    if not sizes:
        return []
    found = []
    h = FNV_BASIS
    for n, byte in enumerate(elf[off:off + max(sizes)], 1):
        h = ((h ^ byte) * FNV_PRIME) & MASK64
        if n in sizes and keys.get(h) == n:
            found.append((h, n))
    return found


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("elf", nargs="?", default=str(ROOT / "work" / "bin" / "EMAIN.elf"),
                    help="decrypted EMAIN.elf (default: work/bin/EMAIN.elf)")
    ap.add_argument("--registry",
                    default=str(ROOT / "gt6" / "src" / "gen" / "spu_workloads_jobs.c"),
                    help="job registry whose keys must be found")
    ap.add_argument("--out", default=str(ROOT / "work" / "spu_jobs" / "dump"),
                    help="output directory for spujob_<FP>_<size>.bin")
    args = ap.parse_args()

    elf = Path(args.elf).read_bytes()
    keys = registry_keys(Path(args.registry))
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    found: dict[int, int] = {}
    candidates = 0
    for start, size in load_ranges(elf):
        end = start + size
        first = (start + 15) & ~15
        for off in range(first, end - 0x18, 16):
            if not is_job_prologue(elf, off):
                continue
            candidates += 1
            for fp, n in match_candidate(elf, off, end, keys):
                if fp in found:
                    continue
                found[fp] = off
                name = f"spujob_{fp:016X}_{n}.bin"
                (out / name).write_bytes(elf[off:off + n])
                print(f"  0x{off:08X}  {n:>6} bytes  -> {name}")

    print(f"{candidates} prologue candidate(s), {len(found)}/{len(keys)} registry job(s) "
          f"written to {out}")
    missing = [f"{fp:016X} ({size} bytes)" for fp, size in sorted(keys.items())
               if fp not in found]
    if missing:
        print("missing: " + ", ".join(missing), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
