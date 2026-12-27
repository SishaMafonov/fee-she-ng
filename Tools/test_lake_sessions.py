"""Check the local playtest accounting without opening Unreal."""
import unittest
from lake_sessions import summarize


def row(t, event, units, cash=10000, rod=1, **fields):
    return dict(seconds=t, event=event, units_left=units, wallet_cents=cash, rod=rod,
                session="fixture", build="test", controlled=False, **fields)


def cast(t, number, units, species, value, rod=1, cash=10000):
    return row(t, "cast", units, cash, rod, cast=number, bait_spent=1, sale_cents=value,
               bait_cost_cents=100, lift="success", species=species, bait="Worms",
               longest_hold_s=9.5, outcome="landed" if value else "released_full")


class JournalTests(unittest.TestCase):
    def test_return_and_upgrade(self):
        rows = [row(0, "start", 10, 50000),
                row(10, "settled", 9, 50000, cast=1),
                cast(30, 1, 9, "Perch", 4000, cash=50000),
                row(50, "shop_open", 9, 50000),
                row(55, "shop", 9, 54000, item="All", delta_cents=4000, quantity=1),
                row(60, "shop", 9, 4000, 2, item="Rod", delta_cents=-50000, quantity=1),
                row(65, "shop", 19, 3000, 2, item="Worms", delta_cents=-1000, quantity=10),
                row(70, "shop_close", 19, 3000, 2),
                row(80, "settled", 18, 3000, 2, cast=2),
                cast(110, 2, 18, "Perch", 0, 2, 3000),
                row(120, "end", 18, 3000, 2)]
        stats = summarize(rows)
        self.assertEqual(stats["issues"], [])
        self.assertEqual(stats["shop_seconds"], 20)
        self.assertEqual(stats["rod_and_bait_s"], 60)
        self.assertEqual(stats["net_value_per_minute_by_rod"], {1: 39, 2: -1})
        self.assertEqual(stats["purchases"], 2)

    def test_recovery_and_interruption(self):
        rows = [row(0, "start", 0, 0), row(2, "shop", 3, 0, item="Emergency worms",
                                         delta_cents=0, quantity=3), row(10, "settled", 2, 0, cast=1)]
        stats = summarize(rows)
        self.assertEqual(stats["issues"], ["incomplete"])
        self.assertEqual(stats["net_value_per_minute_by_rod"], {})

    def test_duplicate_and_wallet_mismatch(self):
        caught = cast(30, 1, 9, "Perch", 4000)
        stats = summarize([row(0, "start", 10), row(10, "settled", 9, cast=1),
                           caught, caught, row(40, "end", 9, 14000)])
        self.assertIn("unmatched cast", stats["issues"])
        self.assertIn("wallet or bait mismatch", stats["issues"])
        self.assertEqual(stats["net_value_per_minute_by_rod"], {})


if __name__ == "__main__":
    unittest.main()
