"""commit_paths.sh: the commit step of the agents' patch landings.

A landing patch that deletes or renames a file used to fail at `git add -- PATH` (the deletion was already staged,
so the old path matched nothing). commit_paths.sh adds only paths that exist and commits exactly the paths given,
so deletions and renames land and nothing else staged is swept in.
"""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "research/tools/commit_paths.sh"


ENV = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
       "GIT_COMMITTER_EMAIL": "t@t"}


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, env=ENV, check=True, capture_output=True, text=True).stdout


@unittest.skipIf(shutil.which("git") is None, "needs git")
class CommitPaths(unittest.TestCase):
    def setUp(self):
        self.repo = tempfile.mkdtemp()
        git(self.repo, "init", "-q")
        for name in ("old.h", "keep.h", "other.h"):
            Path(self.repo, name).write_text(name + "\n")
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-q", "-m", "base")

    def tearDown(self):
        shutil.rmtree(self.repo)

    def run_script(self, *paths):
        return subprocess.run(["sh", str(SCRIPT), "subject", "body", "", *paths], cwd=self.repo, env=ENV,
                              capture_output=True, text=True)

    def test_rename_and_delete_land(self):
        # what `git apply --3way` of a rename + delete patch leaves: deletions staged, new file in the tree
        git(self.repo, "mv", "old.h", "new.h")
        git(self.repo, "rm", "-q", "keep.h")
        Path(self.repo, "other.h").write_text("changed\n")
        r = self.run_script("old.h", "new.h", "keep.h")
        self.assertEqual(r.returncode, 0, r.stderr)
        files = git(self.repo, "ls-tree", "--name-only", "HEAD").split()
        self.assertEqual(sorted(files), ["new.h", "other.h"])
        # other.h was not named, so its change stays uncommitted
        self.assertEqual(git(self.repo, "show", "HEAD:other.h"), "other.h\n")
        self.assertIn("other.h", git(self.repo, "status", "--porcelain"))

    def test_other_staged_changes_not_swept(self):
        Path(self.repo, "other.h").write_text("staged by someone else\n")
        git(self.repo, "add", "other.h")
        Path(self.repo, "keep.h").write_text("mine\n")
        r = self.run_script("keep.h")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(git(self.repo, "show", "--name-only", "--format=", "HEAD").split(), ["keep.h"])


if __name__ == "__main__":
    unittest.main()
