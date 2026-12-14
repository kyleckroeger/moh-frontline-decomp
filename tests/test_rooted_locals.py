"""Rooted locals: a file-local function the unit places but nothing in it calls.

A fragment that places a file-local function whose caller is in another fragment lists
it in `rooted_locals`, because SN's unused-code stripping would drop it: the link input
gets a global label `<name>$root` at its start, which roots it, and the function itself
stays local. No unit needs it since cdbgeom.cpp was merged (2026-12-14), so the case is
made from that unit: its file-local `separate` with the list added.
Skipped until reconstruct.py has run.
"""
import copy
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from data_strip import ROOT_SUFFIX, root_local_functions
from formats import Elf32
from project_build import validate_units
from setup import CONFIG

NAME = "separate__Ffff21EBoxTriSeperatingAxisRfR21EBoxTriSeperatingAxis"


class RootedLocals(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = ROOT / "build/reconstruction/units/cdbgeom/compiled.o"
        if not path.exists():
            raise unittest.SkipTest("Run reconstruct.py first")
        from audit import load_target
        _, cls.original = load_target()
        cls.compiled = path.read_bytes()
        cls.config = json.loads((CONFIG / "cdbgeom.json").read_text())
        cls.config["rooted_locals"] = [NAME]

    def unit(self):
        return copy.deepcopy(self.config)

    def test_a_unit_may_root_a_local_it_places(self):
        validate_units(self.original, [self.unit()])

    def test_a_global_label_marks_the_local_and_code_is_unchanged(self):
        before, after = Elf32(self.compiled), Elf32(root_local_functions(self.compiled, self.unit()))
        local = next(s for s in after.symbols() if s["name"] == NAME)
        label = next(s for s in after.symbols() if s["name"] == NAME + ROOT_SUFFIX)
        self.assertEqual((local["binding"], local["type"]), (0, 2))
        self.assertEqual((label["binding"], label["type"], label["size"]), (1, 0, 0))
        self.assertEqual((label["section"], label["address"]), (local["section"], local["address"]))
        for a, b in zip(before.sections, after.sections):
            if a["flags"] & 2:
                self.assertEqual(before.contents(a), after.contents(b), a["name"])

    def test_nothing_listed_leaves_the_object_alone(self):
        unit = self.unit()
        del unit["rooted_locals"]
        self.assertEqual(root_local_functions(self.compiled, unit), self.compiled)

    def test_a_global_function_cannot_be_rooted(self):
        unit = self.unit()
        unit["rooted_locals"] = ["__ct__10CCDBVolBoxFRC6CDBBox"]
        with self.assertRaisesRegex(ValueError, "Rooted local is not a file-local function the unit places"):
            validate_units(self.original, [unit])
        with self.assertRaisesRegex(ValueError, "Rooted local is not one compiled local function"):
            root_local_functions(self.compiled, unit)

    def test_rooting_needs_unused_code_stripping(self):
        unit = self.unit()
        unit["strip_unused"] = False
        unit["weak_duplicates"] = []  # they need stripping too, and are checked first
        with self.assertRaisesRegex(ValueError, "Rooted locals need a stripping, file-scoped unit"):
            validate_units(self.original, [unit])


if __name__ == "__main__":
    unittest.main()
