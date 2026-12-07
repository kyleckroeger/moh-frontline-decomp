"""Draft notes live in research/drafts/notes/<draft stem>.md, outside the hashed draft file (decision (cs)).

Editing a draft changes its SHA-1 and drops its proven mark in status.tsv, so notes about a draft are kept in a
separate file. Each note must belong to a draft listed in research/drafts/index.tsv.
"""
import csv
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "research/tools"))
from check_draft import NOTES, note_path  # noqa: E402


class DraftNotes(unittest.TestCase):
    def test_note_path(self):
        self.assertEqual(note_path("research/drafts/DoTargetCheck.8001e59c.cpp"),
                         NOTES / "DoTargetCheck.8001e59c.md")
        self.assertEqual(note_path("research/drafts/SFILTER_unpackxalf.80164370.c"),
                         NOTES / "SFILTER_unpackxalf.80164370.md")

    def test_every_note_names_a_draft(self):
        notes = ROOT / NOTES
        if not notes.is_dir():
            return
        rows = csv.DictReader(open(ROOT / "research/drafts/index.tsv"), delimiter="\t")
        expected = {note_path(r["draft"]).name for r in rows}
        for path in sorted(notes.iterdir()):
            if path.name == "README.md":
                continue
            with self.subTest(note=path.name):
                self.assertIn(path.name, expected, "note without a draft in research/drafts/index.tsv")


if __name__ == "__main__":
    unittest.main()
