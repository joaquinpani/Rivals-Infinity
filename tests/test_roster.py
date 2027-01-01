import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import steam_order

class SubscriptionTests(unittest.TestCase):
    def test_unavailable_item_preceding_fighter(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            fighter = root / "42"
            fighter.mkdir()
            (fighter / "config.ini").write_text('[general]\ntype="0"\nname="Test"')
            subscriptions = root / "subscriptions.vdf"
            subscriptions.write_text('"appid" "383980"\n"0" {"publishedfileid" "2195368698"}\n"1" {"publishedfileid" "42"}')
            with patch.object(steam_order, "ROOT", root):
                result = steam_order.read_order(subscriptions)
            self.assertEqual([(f.steam, f.row) for f in result], [("42", 1)])
