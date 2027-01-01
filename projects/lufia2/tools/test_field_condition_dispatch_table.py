"""Checks the listing-backed field condition dispatch inventory."""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import field_condition_dispatch_table as dispatch  # noqa: E402


class FieldConditionDispatchTableTest(unittest.TestCase):
    def test_complete_even_selector_census(self) -> None:
        data = dispatch.collect()
        rows = data["rows"]
        self.assertEqual(data["selector_count"], 128)
        self.assertEqual(data["unique_targets"], 103)
        self.assertEqual([row["selector"] for row in rows], list(range(0, 256, 2)))
        self.assertEqual(data["direct_c_selector_count"], 3)
        self.assertEqual(data["named_event_opcode_targets"], 100)
        self.assertEqual(data["unmatched_targets"], [])
        self.assertEqual(data["unrouted_event_opcode_targets"], [])
        self.assertTrue(all(row["source_routes"] for row in rows
                            if row["event_opcode_handler"]))
        self.assertEqual(
            [(row["selector"], row["table_offset"], row["target"])
             for row in rows if row["direct_c_route"]],
            [(0xA0, 0x00, "80:E15A"),
             (0xA2, 0x02, "80:E458"),
             (0xA4, 0x04, "80:CD88")],
        )
        self.assertEqual(rows[0]["event_opcode_handler"], "EVENT_OP_END")
        self.assertEqual(rows[2]["event_opcode_handler"], "EVENT_OP_SET_VARIABLE_VALUE")
        self.assertEqual(rows[0xF6 // 2]["event_opcode_handler"],
                         "EVENT_OP_OBJECT_BIT_BY_RESULT")


if __name__ == "__main__":
    unittest.main()
