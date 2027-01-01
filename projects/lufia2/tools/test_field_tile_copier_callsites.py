import unittest
from pathlib import Path

from field_tile_copier_callsites import collect


SOURCE_ROOT = Path(__file__).resolve().parents[1] / "upstream/Lufia2SNESRecomp"
EXPECTED = [
    0x80B630, 0x80B703, 0x80B732, 0x80CDFC, 0x80D0E0, 0x80D11D,
    0x838759, 0x83877B, 0x83897F, 0x838B23, 0x83F7A2,
]


class FieldTileCopierCallsitesTests(unittest.TestCase):
    def test_listing_has_expected_direct_callsite_addresses(self):
        self.assertEqual(collect(SOURCE_ROOT), EXPECTED)

    def test_event_and_field_callers_are_separately_represented(self):
        callsites = collect(SOURCE_ROOT)
        self.assertEqual(sum(address >> 16 == 0x80 for address in callsites), 6)
        self.assertEqual(sum(address >> 16 == 0x83 for address in callsites), 5)


if __name__ == "__main__":
    unittest.main()
