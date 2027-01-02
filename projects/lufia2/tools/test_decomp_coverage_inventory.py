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
            "binding": None,
            "binding_selection": None,
            "binding_status": None,
            "generated_binding_source_present": None,
            "reasons": ["structural_poison", "brk_at_808020"],
        }])
        self.assertFalse(native["lle_bridge_source_audit"]["available"])
        self.assertEqual(native["lle_reason_variant_counts"], {"BRK site": 1, "structural_poison": 1})
        self.assertTrue(native["lle_reason_families_overlap"])
        self.assertTrue(any("whole-game decompilation percentage" in item for item in result["interpretation"]))

    def test_cross_checks_lle_metadata_binding_against_generated_source(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            metadata = root / "metadata"
            build = root / "build"
            generated = build / "generated"
            native = build / "lufia2-gen"
            metadata.mkdir()
            generated.mkdir(parents=True)
            native.mkdir()
            (root / "src" / "field").mkdir(parents=True)
            (root / "src" / "field" / "sample.c").write_text("", encoding="utf-8")
            functions = metadata / "functions.toml"
            functions.write_text(
                '[[function]]\naddress = "80:8010"\nstatus = "verified"\n'
                'source = "src/field/sample.c"\n',
                encoding="utf-8",
            )
            manifest = native / "program_manifest.json"
            manifest.write_text(json.dumps({
                "format_version": 3,
                "nodes": {
                    "808010:M1X0": {
                        "disposition": "lle_only",
                        "instruction_count": 3,
                        "reasons": ["structural_poison"],
                    },
                },
                "roots": [],
            }), encoding="utf-8")
            (generated / "decomp_coverage.json").write_text(json.dumps({
                "functions": [{
                    "address": "80:8010",
                    "binding": "Lufia2DecompBridge_808010",
                    "selection": "selected",
                    "status": "verified",
                }],
            }), encoding="utf-8")
            (native / "bank80_v2.c").write_text(
                "RecompReturn _r = Lufia2DecompBridge_808010(cpu);\n",
                encoding="utf-8",
            )

            result = inventory(functions, manifest)
            (native / "bank80_v2.c").write_text(
                "extern RecompReturn Lufia2DecompBridge_808010(CpuState *cpu);\n",
                encoding="utf-8",
            )
            declaration_only = inventory(functions, manifest)

        audit = result["native_program_manifest"]["lle_bridge_source_audit"]
        self.assertTrue(audit["available"])
        self.assertEqual(audit["lle_unique_addresses_with_selected_verified_binding_count"], 1)
        self.assertEqual(audit["generated_bridge_source_present_count"], 1)
        self.assertEqual(audit["missing_generated_bridge_addresses"], [])
        self.assertTrue(result["native_program_manifest"]["lle_only_nodes"][0][
            "generated_binding_source_present"])
        self.assertEqual(declaration_only["native_program_manifest"][
            "lle_bridge_source_audit"]["generated_bridge_source_present_count"], 0)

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
