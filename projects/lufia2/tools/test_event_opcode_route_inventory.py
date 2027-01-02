import unittest
from pathlib import Path

from event_opcode_route_inventory import collect


SOURCE_ROOT = Path(__file__).resolve().parents[1] / "upstream/Lufia2SNESRecomp"


class EventOpcodeRouteInventoryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.inventory = collect(SOURCE_ROOT)

    def test_handler_families_cover_every_enum_constant(self):
        self.assertEqual(len(self.inventory["enum"]), 162)
        self.assertEqual(len(self.inventory["routed"]), 162)
        self.assertEqual(self.inventory["missing"], set())
        self.assertEqual(self.inventory["outside_enum"], set())

    def test_source_route_family_counts(self):
        self.assertEqual(
            {name: len(routes) for name, routes in self.inventory["groups"].items()},
            {
                "EventScriptOpcode": 57,
                "Lufia2EventActorOpcode": 71,
                "Lufia2EventConditionOpcode": 17,
                "kEventCompares table": 12,
                "kEventCellOps table": 9,
            },
        )

    def test_only_four_names_are_shared_by_script_and_actor_routes(self):
        expected = {
            "EVENT_OP_SPAWN_IN_AREA",
            "EVENT_OP_PLACE_OBJECT",
            "EVENT_OP_OBJECT_TILES_AT",
            "EVENT_OP_OBJECT_TILES_AT_POSITION",
        }
        shared = {
            name for name, routes in self.inventory["multi_route"].items()
            if "EventScriptOpcode" in routes
            and "Lufia2EventActorOpcode" in routes
        }
        self.assertEqual(shared, expected)
        self.assertEqual(set(self.inventory["multi_route"]), expected)


if __name__ == "__main__":
    unittest.main()
