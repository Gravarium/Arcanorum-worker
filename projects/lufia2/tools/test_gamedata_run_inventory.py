import unittest

from gamedata_run_inventory import parse_layout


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


if __name__ == "__main__":
    unittest.main()
