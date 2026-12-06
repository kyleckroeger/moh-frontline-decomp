"""Data-only units: an original file record with data section symbols and no code.

gcscratchpad.cpp contributes only .bss (g_scratch_pad) and .sdata (SPR_BEGIN, SPR_END).
Its unit has no code section and no function, and says so with "data_only".
"""
import copy
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from project_build import validate_units
from setup import CONFIG, ORIG


class DataOnlyUnits(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (ORIG / "Moh2RelGC.elf").exists():
            raise unittest.SkipTest("Original executable is not imported")
        from audit import load_target
        _, cls.original = load_target()

    def unit(self):
        return copy.deepcopy(json.loads((CONFIG / "gcscratchpad.json").read_text()))

    def test_data_only_unit_is_valid(self):
        unit = self.unit()
        self.assertIs(unit["data_only"], True)
        validate_units(self.original, [unit])

    def test_unit_without_code_must_say_data_only(self):
        unit = self.unit()
        del unit["data_only"]
        with self.assertRaisesRegex(ValueError, "one section of each covered code kind"):
            validate_units(self.original, [unit])

    def test_data_only_unit_has_no_code(self):
        unit = self.unit()
        unit["sections"].append({"name": ".text", "address": "0x800dd5a8", "size": 4, "type": 1})
        with self.assertRaisesRegex(ValueError, "data-only unit"):
            validate_units(self.original, [unit])

    def test_data_only_unit_needs_a_file_record(self):
        unit = self.unit()
        del unit["original_file"], unit["original_file_index"]
        with self.assertRaisesRegex(ValueError, "data-only unit"):
            validate_units(self.original, [unit])


if __name__ == "__main__":
    unittest.main()
