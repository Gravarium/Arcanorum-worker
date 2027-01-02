import unittest

from gamedata_run_inventory import find_run, lorom_offset, parse_layout, parse_runs


class GameDataRunInventoryTests(unittest.TestCase):
    def test_decodes_type_and_length_and_checks_image_total(self):
        source = """
        enum { LUFIA2_GAME_DATA_IMAGE_SIZE = 6 };
        static const uint32_t kGameDataRuns[] = {16, 25, 10};
        """
        image_size, counts, payloads = parse_layout(source)
        self.assertEqual(image_size, 6)
        self.assertEqual(counts, {0: 1, 1: 1, 2: 1})
        self.assertEqual(payloads, {0: 2, 1: 3, 2: 1})

    def test_rejects_mismatched_image_length(self):
        source = """
        enum { LUFIA2_GAME_DATA_IMAGE_SIZE = 7 };
        static const uint32_t kGameDataRuns[] = {16, 25, 10};
        """
        with self.assertRaisesRegex(ValueError, "expected 7"):
            parse_layout(source)

    def test_rejects_unknown_file_type(self):
        source = """
        enum { LUFIA2_GAME_DATA_IMAGE_SIZE = 1 };
        static const uint32_t kGameDataRuns[] = {15};
        """
        with self.assertRaisesRegex(ValueError, "invalid packed"):
            parse_layout(source)

    def test_locates_lorom_address_in_packed_table_run(self):
        source = """
        enum { LUFIA2_GAME_DATA_IMAGE_SIZE = 6 };
        static const uint32_t kGameDataRuns[] = {16, 25, 10};
        """
        _, runs = parse_runs(source)
        offset = lorom_offset(0x80, 0x8003)
        run = find_run(runs, offset)
        self.assertEqual(offset, 3)
        self.assertEqual(run["index"], 1)
        self.assertEqual(run["kind_name"], "text")
        self.assertEqual((run["start"], run["end"]), (2, 5))


if __name__ == "__main__":
    unittest.main()
