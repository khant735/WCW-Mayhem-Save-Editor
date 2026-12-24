import unittest
from audit_caw_presets import find_source

class PresetSourceTest(unittest.TestCase):
    def test_base_precedes_group_for_first_layer(self):
        index = {("skin1.psh", "ch1"): [(b"base", 64, 64)],
                 ("chests.psh", "ch1"): [(b"group", 64, 64)]}
        self.assertEqual(find_source(index, "skin1.psh", "chests.psh", "CH1 ", 0)[1], b"base")
        self.assertEqual(find_source(index, "skin1.psh", "chests.psh", "CH1 ", 4)[1], b"group")
        index.pop(("skin1.psh", "ch1"))
        self.assertEqual(find_source(index, "skin1.psh", "chests.psh", "ch1", 0)[1], b"group")

    def test_missing_and_ambiguous(self):
        self.assertEqual(find_source({}, "skin1.psh", "heads.psh", "hd10", 0)[0]["status"], "missing")
        index = {("heads.psh", "hd10"): [(b"a", 64, 96), (b"b", 64, 96)]}
        self.assertEqual(find_source(index, "skin1.psh", "heads.psh", "hd10", 0)[0]["status"], "ambiguous")

if __name__ == "__main__":
    unittest.main()
