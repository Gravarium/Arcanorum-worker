"""Checks the listing-backed field condition dispatch inventory."""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import field_condition_dispatch_table as dispatch  # noqa: E402


class FieldConditionDispatchTableTest(unittest.TestCase):
    def test_complete_even_table_slot_census(self) -> None:
        data = dispatch.collect()
        rows = data["rows"]
        self.assertEqual(data["table_entry_count"], 128)
        self.assertEqual(data["unique_targets"], 103)
        self.assertEqual([row["table_index"] for row in rows], list(range(0, 256, 2)))
        self.assertEqual(data["known_source_indices"], [0, 2, 4])
        self.assertEqual(
            [(row["table_index"], row["return_address"], row["family"])
             for row in data["source_callers"]],
            [(0, "80:E158", "leader condition list"),
             (2, "80:E39E", "cell condition list"),
             (4, "80:CD7F", "object condition list")],
        )
        self.assertEqual(data["direct_c_entry_count"], 3)
        self.assertEqual(data["named_event_opcode_targets"], 100)
        self.assertEqual(data["unmatched_targets"], [])
        self.assertEqual(data["unrouted_event_opcode_targets"], [])
        self.assertTrue(all(row["source_routes"] for row in rows
                            if row["event_opcode_handler"]))
        self.assertEqual(
            [(row["table_index"], row["target"])
             for row in rows if row["direct_c_route"]],
            [(0x00, "80:E15A"),
             (0x02, "80:E458"),
             (0x04, "80:CD88")],
        )
        by_index = {row["table_index"]: row for row in rows}
        self.assertEqual(by_index[0x60]["event_opcode_handler"], "EVENT_OP_END")
        self.assertEqual(by_index[0x64]["event_opcode_handler"],
                         "EVENT_OP_SET_VARIABLE_VALUE")
        self.assertEqual(by_index[0x56]["event_opcode_handler"],
                         "EVENT_OP_OBJECT_BIT_BY_RESULT")


if __name__ == "__main__":
    unittest.main()
