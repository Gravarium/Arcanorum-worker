# Text-data catalog and export pipeline

## Scope and evidence

This is a source inventory of the pinned `scripts/text_tool.py`, `scripts/text_strings.json`, and the upstream `README.md` / `scripts/TRANSLATIONS.md`. It does not decode original strings or establish NPC-to-dialogue reachability. No ROM or exported `gamedata/` files were present under `/workspace` during this check.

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

This check reads repository metadata only. Exporting actual strings requires a compatible extracted data image and is not simulated here.
