import unittest
from pathlib import Path

from field_event_callsite_inventory import collect


SOURCE_ROOT = Path(__file__).resolve().parents[1] / "upstream/Lufia2SNESRecomp"
EXPECTED = [
    (9856, 0x80DDEA), (10817, 0x80E7E6), (10835, 0x80E80D),
    (10854, 0x80E83E), (11169, 0x80EADC), (42048, 0x838233),
    (42270, 0x838456), (42357, 0x83852C), (42396, 0x8385A5),
    (47599, 0x83B4F2), (47757, 0x83B663), (48570, 0x83BE21),
    (49036, 0x83C2A8), (49130, 0x83C384), (52372, 0x83E268),
    (53293, 0x83EAAD), (53442, 0x83EC1C), (53610, 0x83EDB9),
    (53771, 0x83EF3C), (53911, 0x83F094), (54550, 0x83F7F2),
    (89472, 0x8EB026), (89746, 0x8EB2A7),
]


class FieldEventCallsiteInventoryTests(unittest.TestCase):
    def test_listing_has_expected_direct_callsite_addresses(self):
        rows = collect(SOURCE_ROOT)
        self.assertEqual([(row["line"], row["address"]) for row in rows], EXPECTED)


if __name__ == "__main__":
    unittest.main()
