import json
import tomllib
import unittest
from pathlib import Path

from battle_effect_opcode_table_inventory import (
    collect, extract_words, lorom_offset,
)


class BattleEffectOpcodeTableInventoryTests(unittest.TestCase):
    def test_lorom_table_word_extraction(self):
        image = bytearray(0x280000)
        start = lorom_offset(0x81, 0x8C5C)
        image[start:start + 6] = bytes((0x5B, 0x91, 0x13, 0x9E, 0x5A, 0x8C))
        self.assertEqual(extract_words(bytes(image), count=3),
                         [0x915B, 0x9E13, 0x8C5A])

    def test_usa_table_joins_sound_opcode(self):
        root = Path(__file__).resolve().parents[1] / "upstream/Lufia2SNESRecomp"
        inventory = collect(root)
        self.assertEqual(inventory["entry_count"], 256)
        self.assertEqual(inventory["unique_targets"], 136)
        self.assertEqual(inventory["default_entry_count"], 99)
        self.assertEqual(inventory["named_unique_targets"], 125)
        self.assertEqual(inventory["unique_listing_brk_targets"], 9)
        self.assertEqual(inventory["unique_listing_self_branch_targets"], 2)
        self.assertEqual(inventory["default_handler_bytes"], "80 FE")
        sound = inventory["rows"][0x70]
        self.assertEqual(sound["target"], "81:9E13")
        self.assertEqual(sound["function_names"], ["Lufia2BattleEffectSendSoundCommand"])
        self.assertTrue(all(row["default_handler"] for row in inventory["rows"]
                            if row["target"] == "81:8C5A"))
        self.assertEqual(
            {row["game_data_run"]["kind_name"]
             for row in inventory["unjoined_targets"]},
            {"code-omitted"},
        )
        self.assertEqual(
            [row["game_data_run"]["index"] for row in inventory["unjoined_targets"]],
            [220] * 9 + [222],
        )
        self.assertEqual(
            [row["listing_entry_bytes"] for row in inventory["unjoined_targets"]],
            ["00 C2", "00 5A", "00 A7", "00 A9", "00 A7", "00 A9",
             "00 00", "00 80", "80 FE", "00 A9"],
        )
        self.assertEqual(
            [row["opcodes"] for row in inventory["unjoined_targets"]],
            [[0x24, 0x25, 0x26], [0x29, 0x2A, 0x2B], [0x32],
             list(range(0x35, 0x36)) + list(range(0x40, 0x50)), [0x58],
             [0x86], [0x8A], [0x8B], [0x8C, 0x8D], [0x92, 0x93]],
        )

    def test_unmatched_brk_targets_match_lle_manifest_entries(self):
        repo_root = Path(__file__).resolve().parents[3]
        manifest_path = (repo_root / "build/audit-linux-clean-gl/lufia2-gen/"
                         "program_manifest.json")
        if not manifest_path.is_file():
            self.skipTest("clean-GL native manifest is not present")

        inventory = collect(repo_root / "projects/lufia2/upstream/Lufia2SNESRecomp")
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        source_root = repo_root / "projects/lufia2/upstream/Lufia2SNESRecomp"
        metadata = tomllib.loads(
            (source_root / "lib/lufia2-decomp/metadata/functions.toml")
            .read_text(encoding="utf-8")
        )
        named_addresses = {
            function["address"] for function in metadata["function"]
        }
        lle_unmatched = {
            f"{node['key']['pc24'] >> 16:02X}:{node['key']['pc24'] & 0xFFFF:04X}"
            for node in manifest["nodes"].values()
            if node["disposition"] == "lle_only"
            and f"{node['key']['pc24'] >> 16:02X}:"
            + f"{node['key']['pc24'] & 0xFFFF:04X}" not in named_addresses
        }
        listed_brk = {
            row["target"] for row in inventory["unjoined_targets"]
            if row["listing_entry_bytes"].startswith("00")
        }
        self.assertEqual(len(lle_unmatched), 9)
        self.assertEqual(listed_brk, lle_unmatched)


if __name__ == "__main__":
    unittest.main()
