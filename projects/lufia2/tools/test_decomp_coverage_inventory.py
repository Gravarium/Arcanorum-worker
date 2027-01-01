import json
import tempfile
import unittest
from pathlib import Path

from decomp_coverage_inventory import inventory


class DecompCoverageInventoryTests(unittest.TestCase):
    def test_keeps_function_and_cfg_inventories_separate(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            metadata = root / "metadata"
            metadata.mkdir()
            (root / "src" / "menu").mkdir(parents=True)
            (root / "src" / "field").mkdir(parents=True)
            (root / "src" / "menu" / "sample.c").write_text("", encoding="utf-8")
            (root / "src" / "field" / "sample.c").write_text("", encoding="utf-8")
            functions = metadata / "functions.toml"
            manifest = root / "manifest.json"
            functions.write_text(
                'format = 1\n[[function]]\naddress = "80:8000"\nstatus = "verified"\nsource = "src/menu/sample.c"\n'
                '[[function]]\naddress = "80:8010"\nstatus = "draft"\nsource = "src/field/sample.c"\n',
                encoding="utf-8",
            )
            manifest.write_text(json.dumps({
                "format_version": 3,
                "nodes": {
                    "808000:M1X0": {"disposition": "aot_eligible", "instruction_count": 7},
                    "808000:M0X0": {"disposition": "aot_eligible", "instruction_count": 5},
                    "808010:M1X0": {
                        "disposition": "lle_only",
                        "instruction_count": 3,
                        "reasons": ["structural_poison", "brk_at_808020"],
                    },
                },
                "roots": [{"pc24": 0x808000, "m": 1, "x": 0}],
            }), encoding="utf-8")

            result = inventory(functions, manifest)

        self.assertEqual(result["function_metadata"]["entry_count"], 2)
        self.assertEqual(result["function_metadata"]["status_counts"], {"draft": 1, "verified": 1})
        self.assertEqual(result["function_metadata"]["source_group_entry_counts"], {"field": 1, "menu": 1})
        self.assertEqual(result["function_metadata"]["distinct_source_file_count"], 2)
        self.assertEqual(result["function_metadata"]["missing_source_file_paths"], [])
        native = result["native_program_manifest"]
        self.assertEqual(native["cfg_variant_count"], 3)
        self.assertEqual(native["disposition_counts"], {"aot_eligible": 2, "lle_only": 1})
        self.assertEqual(native["instruction_count_sum_by_variant"], {"aot_eligible": 12, "lle_only": 3})
        self.assertEqual(native["root_context_count"], 1)
        self.assertEqual(native["lle_only_unique_entry_address_count"], 1)
        self.assertEqual(native["lle_entry_address_metadata_match_count"], 1)
        self.assertEqual(native["lle_entry_addresses_without_function_metadata"], [])
        self.assertEqual(native["lle_only_nodes"], [{
            "cfg_variant": "808010:M1X0",
            "instruction_count": 3,
            "function_name": None,
            "source": "src/field/sample.c",
            "reasons": ["structural_poison", "brk_at_808020"],
        }])
        self.assertEqual(native["lle_reason_variant_counts"], {"BRK site": 1, "structural_poison": 1})
        self.assertTrue(native["lle_reason_families_overlap"])
        self.assertTrue(any("whole-game decompilation percentage" in item for item in result["interpretation"]))

    def test_rejects_duplicate_function_addresses(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            functions = root / "functions.toml"
            manifest = root / "manifest.json"
            functions.write_text(
                '[[function]]\naddress = "80:8000"\n[[function]]\naddress = "80:8000"\n',
                encoding="utf-8",
            )
            manifest.write_text(json.dumps({"nodes": {}, "roots": []}), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "duplicate addresses"):
                inventory(functions, manifest)

    def test_rejects_invalid_root_width(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            functions = root / "functions.toml"
            manifest = root / "manifest.json"
            functions.write_text('[[function]]\naddress = "80:8000"\n', encoding="utf-8")
            manifest.write_text(json.dumps({
                "nodes": {},
                "roots": [{"pc24": 0x808000, "m": 2, "x": 0}],
            }), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "invalid PC or M/X width"):
                inventory(functions, manifest)


if __name__ == "__main__":
    unittest.main()
