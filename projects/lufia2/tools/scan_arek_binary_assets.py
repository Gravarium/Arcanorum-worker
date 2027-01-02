#!/usr/bin/env python3
"""Search checked-in opaque assets for literal Arek/Daos ASCII fragments."""

from __future__ import annotations

import argparse
from pathlib import Path


ASSET_SUFFIXES = {
    ".bps",
    ".ips",
    ".bin",
    ".png",
    ".bmp",
    ".raw",
    ".dat",
    ".sfc",
    ".smc",
    ".spc",
}
TERMS = (b"arek", b"arec", b"daos")


def scan(root: Path) -> tuple[int, int, list[tuple[Path, tuple[str, ...]]]]:
    candidates: list[Path] = []
    for path in root.rglob("*"):
        if not path.is_file() or path.suffix.lower() not in ASSET_SUFFIXES:
            continue
        if ".git" in path.parts or "build" in path.parts:
            continue
        candidates.append(path)

    total_bytes = 0
    hits: list[tuple[Path, tuple[str, ...]]] = []
    for path in sorted(candidates):
        data = path.read_bytes().lower()
        total_bytes += len(data)
        found = tuple(term.decode("ascii") for term in TERMS if term in data)
        if found:
            hits.append((path, found))
    return len(candidates), total_bytes, hits


def main() -> int:
    default_root = Path(__file__).resolve().parents[1] / "upstream/Lufia2SNESRecomp"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", nargs="?", type=Path, default=default_root)
    args = parser.parse_args()
    if not args.root.is_dir():
        parser.error(f"not a directory: {args.root}")

    count, total_bytes, hits = scan(args.root)
    print(f"scanned {count} binary/asset files ({total_bytes} bytes)")
    print(f"raw ASCII term-hit files: {len(hits)}")
    for path, terms in hits:
        print(f"{path}: {', '.join(terms)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
