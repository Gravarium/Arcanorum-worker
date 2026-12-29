import unittest

from battle_opcode_table_inventory import collect


class BattleOpcodeTableInventoryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.inventory = collect()
        cls.rows = cls.inventory["rows"]

    def test_table_and_handler_counts(self):
        self.assertEqual(self.inventory["table_start"], "85:B483")
        self.assertEqual(self.inventory["entry_count"], 93)
        self.assertEqual(self.inventory["unique_targets"], 90)
        self.assertEqual(self.inventory["named_handler_targets"], 85)
        self.assertEqual(self.inventory["c_case_entries"], 85)
        self.assertEqual(self.inventory["c_default_handoff_entries"], 0)
        self.assertEqual(self.inventory["original_brk_entries"], 8)
        self.assertEqual(self.inventory["unmatched_entries"], 0)

    def test_all_unannotated_routes_are_table_joined(self):
        expected = {
            0x1E: "BATTLE_OP_STATUS_MESSAGE",
            0x2C: "BATTLE_OP_SPELL_ACTION",
            0x2D: "BATTLE_OP_SUMMON_ENEMY",
            0x3D: "BATTLE_OP_PLAY_EFFECT",
            0x47: "BATTLE_OP_DISPLAY_MESSAGE",
        }
        for opcode, name in expected.items():
            with self.subTest(opcode=opcode):
                self.assertEqual(self.rows[opcode]["handler"], name)
                self.assertIsNone(self.rows[opcode]["source_opcode_comment"])

    def test_brk_routes_match_listing_targets(self):
        actual = {
            row["opcode"]: row["target"]
            for row in self.rows
            if row["route"] == "original BRK"
        }
        self.assertEqual(actual, {
            0x02: "85:B550",
            0x31: "85:BBA1",
            0x33: "85:BCCD",
            0x34: "85:BCCE",
            0x38: "85:BD2B",
            0x39: "85:BD2B",
            0x3A: "85:BD2B",
            0x3B: "85:BD2B",
        })

    def test_source_opcode_comments_match_table(self):
        for row in self.rows:
            comment = row["source_opcode_comment"]
            if comment is not None:
                with self.subTest(opcode=row["opcode"], handler=row["handler"]):
                    self.assertEqual(comment, row["opcode"])


if __name__ == "__main__":
    unittest.main()
