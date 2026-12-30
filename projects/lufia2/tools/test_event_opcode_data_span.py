import unittest

from event_opcode_data_span import missing_candidates, packed_runs, table_capacity


class EventOpcodeDataSpanTests(unittest.TestCase):
    def test_decodes_packed_runs(self):
        source = "static const uint32_t kGameDataRuns[] = {38, 32};"
        self.assertEqual(packed_runs(source), [38, 32])

    def test_capacity_is_remaining_words_in_table_file_run(self):
        # $80:8002 maps to image offset 2; 2 bytes remain in the type-6 run.
        self.assertEqual(table_capacity([38, 32], 0x808002), (2, 0, 4, 1))

    def test_rejects_address_in_non_table_run(self):
        with self.assertRaisesRegex(ValueError, "expected tables"):
            table_capacity([32, 38], 0x808002)

    def test_lists_only_holes_inside_candidate_domain(self):
        self.assertEqual(missing_candidates(4, {0, 2}), [1, 3])

    def test_rejects_annotation_outside_candidate_domain(self):
        with self.assertRaisesRegex(ValueError, "exceeds"):
            missing_candidates(2, {2})


if __name__ == "__main__":
    unittest.main()
