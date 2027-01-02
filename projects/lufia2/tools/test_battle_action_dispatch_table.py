import unittest

from battle_action_dispatch_table import collect


class BattleActionDispatchTableTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = collect()
        cls.rows = cls.data["rows"]

    def test_table_shape_and_handler_joins(self):
        self.assertEqual(self.data["table"], "81:A867")
        self.assertEqual(self.data["entry_count"], 32)
        self.assertEqual(self.data["unique_targets"], 18)
        self.assertEqual(self.data["named_targets"], 32)
        self.assertEqual(self.data["unjoined_targets"], [])

    def test_exact_usa_listing_dispatch_map(self):
        expected = [
            "Lufia2BattleSkipAction",
            "Lufia2BattleAttackAction",
            "Lufia2BattleBeginSpellAction",
            "Lufia2BattleBeginItemAction",
            "Lufia2BattleDefendAction",
            "Lufia2BattleContinueAction",
            "Lufia2BattleCollectiveAction",
            "Lufia2BattleAction07",
            "Lufia2BattleIpAction",
            "Lufia2BattleBeginUncostedSpellAction",
            "Lufia2BattleContinueAction",
            "Lufia2BattleCapsuleAction",
            "Lufia2BattleWaitAction",
            "Lufia2BattleAlternateAttackAction",
            "Lufia2BattleWaitLongAction",
            "Lufia2BattleFollowupAction",
            "Lufia2BattleSkipAction",
            "Lufia2BattleAttackAction",
            "Lufia2BattleSpellAction",
            "Lufia2BattleItemAction",
            "Lufia2BattleDefendAction",
            "Lufia2BattleContinueAction",
            "Lufia2BattleCollectiveAction",
            "Lufia2BattleAction07",
            "Lufia2BattleIpAction",
            "Lufia2BattleUncostedSpellAction",
            "Lufia2BattleSkipAction",
            "Lufia2BattleCapsuleAction",
            "Lufia2BattleWaitAction",
            "Lufia2BattleAlternateAttackAction",
            "Lufia2BattleWaitLongAction",
            "Lufia2BattleSkipAction",
        ]
        self.assertEqual([row["handler_names"][0] for row in self.rows], expected)


if __name__ == "__main__":
    unittest.main()
