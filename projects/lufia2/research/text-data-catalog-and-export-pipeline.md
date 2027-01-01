# Text-data catalog and export pipeline

## Scope and evidence

This is a source inventory of the pinned `scripts/text_tool.py`, `scripts/text_strings.json`, and the upstream `README.md` / `scripts/TRANSLATIONS.md`. It does not decode original strings or establish NPC-to-dialogue reachability. No ROM or exported `gamedata/` files were present under `/workspace` during this check.

## First-start ROM and game-data export

The host's `LoadVerifiedRom` accepts the supported 2,621,440-byte US image and 3,145,728-byte European image sizes; if the on-disk file has a 512-byte copier header (size modulo 1024 equals 512), it strips that header before validation. It then requires an allowlisted SHA-1. The source lists US SHA-1 `a89931c1f29b161b8be717dfab4a4adb54b42b84`; this is the pinned program's expected digest, not a hash freshly calculated from a mounted file here.

For the US base, `LoadGameImage` verifies the ROM, applies the shrine-graphics repair, exports the resulting image to six files, and reloads them. The file names are `text.dat`, `font.dat`, `graphics.dat`, `music.dat`, `maps.dat`, and `tables.dat`. If exporting or reloading those files fails on this base path, the source logs that the ROM stays in use and still returns the ROM image; therefore `gamedata` is the normal persisted source, not a hard prerequisite for that session. The packed run list in `lufia2_game_data_layout.h` has 1,237 runs over the `0x2804C8`-byte image: 602 type-0 code runs (197,931 bytes, omitted from exported data) and 635 data runs. The tool can summarize these from the pinned header:

| File type | Runs | Payload bytes | Serialized bytes including 20-byte header and 8-byte descriptors |
| --- | ---: | ---: | ---: |
| Text | 10 | 283,749 | 283,849 |
| Font | 1 | 1,680 | 1,708 |
| Graphics | 8 | 1,226,682 | 1,226,766 |
| Music | 3 | 126,618 | 126,662 |
| Maps | 4 | 661,445 | 661,497 |
| Tables | 609 | 124,559 | 129,451 |

Each `L2GD` file stores version 1, type, image size, range count, CRC-32, then the range descriptors and payload. The loader checks the header/version, range bounds, payload coverage and CRC; the US set also uses pinned expected per-file CRC-32 values. For supported European imports, the host applies embedded BPS patch data and stores a language text file plus shared base assets. A Japanese build uses a separate whole-image data file. This describes the source pipeline; no actual file was generated in this pass.

## What the checked-in tool describes

`text_tool.py` consumes the `gamedata/` image written by the game after its first start from an unchanged supported ROM. The README says the ROM can then be removed. The tool's `Image` model expects a `0x2804C8`-byte base image, with an extended area beginning at `0x288000`; its CLI defaults to `--data gamedata`. Thus this tool is an exporter/editor for extracted game data, not a way to reconstruct missing ROM text from the repository alone.

The `collect(image)` path inventories these statically sized name tables:

| Kind | Declared entries | Source table |
| --- | ---: | --- |
| Item names | 467 | fixed-width records |
| Spell names | 40 | fixed-width records |
| Monster names | 224 | fixed-width records |
| Capsule names | 35 | fixed-width records |
| Technique text | 168 | pointer table |
| Skill text | 78 | pointer table |
| Battle labels | 7 | pointer table |
| Attack labels | 138 | pointer table |
| Town text | 28 | pointer table |

These are source-declared table lengths, not a verified count of unique visible strings. The description count is calculated from pointers in the data image. The export also decodes map names, menu strings, and scene text: it iterates scene indices `0..241`, resolves scene runs and dictionary references from the image, and exports each run separately. The actual number and contents of those runs are data-dependent and cannot be established from the source constants alone.

`text_strings.json` has 112 rows, all with unique US root addresses. The rows have five fields each: US address, usage kind, and three other-edition addresses. Usage kinds count as 93 `vm`, 16 `copy`, and 3 `plain`; the US roots occur in banks `$84` (21), `$85` (35), and `$8E` (56). `menu_rows()` reads this JSON, and `collect()` uses its roots to walk menu-string units and pointer references. The JSON stores address/use metadata, not visible string bytes.

## What this establishes and what remains unknown

- **Confirmed:** the pinned project has a defined extraction/export pipeline for names, descriptions, menu text, map names, and scene text. Its indexed table lengths and 242-scene loop are explicit in source.
- **Confirmed:** the menu-root JSON is metadata only; menu text content must be read from the extracted game-data image. Scene text and dictionary expansion also require that image.
- **Unknown:** exact English string values, per-scene run inventory, all text/control operands in authored scripts, concrete NPC/event/map joins, and the original table bytes. No `gamedata/` directory, `text-*.dat`, `.sfc`, or `.smc` file was found under `/workspace` in this pass.

## Reproduction

From the archive checkout root, this small source-data check reports the JSON row count, unique US roots, usage kinds, address banks, and row widths:

```sh
python3 - <<'PY'
import json
from collections import Counter
from pathlib import Path
rows = json.loads(Path('projects/lufia2/upstream/Lufia2SNESRecomp/scripts/text_strings.json').read_text())
print('rows', len(rows), 'unique US roots', len({row[0] for row in rows}))
print('kinds', dict(sorted(Counter(row[1] for row in rows).items())))
print('US banks', dict(sorted(Counter(f'{int(row[0], 16) >> 16:02X}' for row in rows).items())))
print('row widths', dict(sorted(Counter(map(len, rows)).items())))
PY
```

The archived run-table inventory tool checks that the packed run lengths sum to the declared image size and reports per-file byte counts:

```sh
python3 projects/lufia2/tools/gamedata_run_inventory.py
```

The JSON check reads repository metadata only. Exporting actual strings requires a compatible extracted data image and is not simulated here.

## Refreshed active-workspace file check

A follow-up search checked `/workspace`, `/mnt/data`, and `/tmp` for `.sfc`/`.smc` images and the exported `text.dat`, `maps.dat`, and `tables.dat` files. None were present in the locations accessible to this task. This confirms that the export pipeline is still prepared but has no active original-data input; earlier chat upload references do not make a ROM available to this workspace. The archive can continue source-only VM and pointer analysis, but cannot produce authored dialogue, map/event joins, or hash-verified table rows until the exact US image is mounted here.
