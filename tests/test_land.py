"""research/tools/land.sh runs the full check and commits only the named paths and the files it regenerates.

The test runs it in a scratch repository whose tools/ are stand-ins for reconstruct, progress capture, port_manifest
and sync_docs.
"""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ENV = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
       "GIT_COMMITTER_EMAIL": "t@t"}

STUBS = {
    "tools/reconstruct.py": "print('Complete image identical')\n",
    "tools/progress_report.py": "open('progress/GMFE69.snapshot.json', 'a').write('x\\n')\nprint('captured')\n",
    "tools/port_manifest.py": "open('progress/GMFE69.port_manifest.json', 'a').write('x\\n')\n",
    "tools/sync_docs.py": "open('README.md', 'a').write('status\\n')\nprint('Updated: README.md')\n",
    "tests/test_ok.py": "import unittest\nclass T(unittest.TestCase):\n    def test(self): pass\n",
}
FILES = ["README.md", "docs/Remaining.md", "docs/Game.md", "progress/GMFE69.snapshot.json",
         "progress/GMFE69.port_manifest.json", "config/GMFE69/project.json", "src/mine.cpp", "src/other.cpp",
         "research/notes/other.md", "research/tools/other.py"]


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, env=ENV, check=True, capture_output=True, text=True).stdout


@unittest.skipIf(shutil.which("git") is None, "needs git")
class Land(unittest.TestCase):
    def setUp(self):
        self.repo = Path(tempfile.mkdtemp())
        for name in FILES:
            (self.repo / name).parent.mkdir(parents=True, exist_ok=True)
            (self.repo / name).write_text('["a.json"]\n' if name.endswith("project.json") else name + "\n")
        for name, text in STUBS.items():
            (self.repo / name).parent.mkdir(parents=True, exist_ok=True)
            (self.repo / name).write_text(text)
        tools = self.repo / "research/tools"
        for name in ("land.sh", "commit_paths.sh"):
            shutil.copy(ROOT / "research/tools" / name, tools / name)
        git(self.repo, "init", "-q")
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-q", "-m", "base")
        # other work in progress outside the build inputs: it must stay uncommitted
        (self.repo / "research/tools/other.py").write_text("an edit\n")
        (self.repo / "research/notes/other.md").write_text("staged\n")
        git(self.repo, "add", "research/notes/other.md")
        (self.repo / "research/notes/untracked.md").write_text("a new file\n")

    def tearDown(self):
        shutil.rmtree(self.repo)

    def land(self, *args):
        return subprocess.run(["sh", "research/tools/land.sh", *args], cwd=self.repo, env=ENV,
                              capture_output=True, text=True)

    def committed(self):
        return sorted(git(self.repo, "show", "--name-only", "--format=", "HEAD").split())

    def assert_other_work_untouched(self):
        status = git(self.repo, "status", "--porcelain")
        for path in ("research/tools/other.py", "research/notes/other.md", "research/notes/untracked.md"):
            self.assertIn(path, status)

    def assert_nothing_committed(self):
        self.assertEqual(git(self.repo, "log", "--format=%s"), "base\n")

    def test_only_named_and_regenerated_paths(self):
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("subject", "body", "src/mine.cpp")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.committed(), ["README.md", "progress/GMFE69.port_manifest.json",
                                            "progress/GMFE69.snapshot.json", "src/mine.cpp"])
        self.assertEqual(git(self.repo, "log", "-1", "--format=%B").strip(), "subject\n\nbody")
        self.assert_other_work_untouched()

    def test_new_deleted_and_renamed_files(self):
        (self.repo / "src/other.cpp").unlink()
        git(self.repo, "mv", "src/mine.cpp", "src/renamed.cpp")
        (self.repo / "src/newdir").mkdir()
        (self.repo / "src/newdir/new.cpp").write_text("new\n")  # an untracked directory is listed file by file
        r = self.land("subject", "", "src/mine.cpp", "src/renamed.cpp", "src/other.cpp", "src/newdir/new.cpp")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        files = git(self.repo, "ls-tree", "-r", "--name-only", "HEAD", "src").split()
        self.assertEqual(files, ["src/newdir/new.cpp", "src/renamed.cpp"])
        self.assert_other_work_untouched()

    def assert_unnamed_stop(self, r, path):
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("THAT YOU DID NOT NAME", r.stdout)
        self.assertIn("  " + path + "\n", r.stdout)
        self.assert_nothing_committed()

    def test_unnamed_source_change_stops(self):
        (self.repo / "src/other.cpp").write_text("an edit\n")
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("subject", "body", "src/mine.cpp")
        self.assert_unnamed_stop(r, "src/other.cpp")
        self.assertNotIn("src/mine.cpp\n", r.stdout)

    def test_unnamed_staged_header_stops(self):
        (self.repo / "include").mkdir()
        (self.repo / "include/other.h").write_text("staged\n")
        git(self.repo, "add", "include/other.h")
        self.assert_unnamed_stop(self.land("subject", "body", "src/mine.cpp"), "include/other.h")

    def test_unnamed_untracked_manifest_stops(self):
        (self.repo / "config/GMFE69/probe.json").write_text("{}\n")
        self.assert_unnamed_stop(self.land("subject", "body", "src/mine.cpp"), "config/GMFE69/probe.json")

    def test_ignored_build_output_does_not_stop(self):
        (self.repo / ".gitignore").write_text("build/\n")
        git(self.repo, "add", ".gitignore")
        git(self.repo, "commit", "-q", "-m", "base")
        (self.repo / "src/build").mkdir()
        (self.repo / "src/build/out.o").write_text("obj\n")
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("subject", "body", "src/mine.cpp")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_generated_document_with_a_hand_edit_stops(self):
        (self.repo / "docs/Game.md").write_text("a hand edit\n")
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("subject", "body", "src/mine.cpp")
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("GENERATED DOCUMENT CHANGED BY HAND", r.stdout)
        self.assert_nothing_committed()
        r = self.land("subject", "body", "src/mine.cpp", "docs/Game.md")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_failed_check_commits_nothing(self):
        checks = {
            "tools/reconstruct.py": ("print('Mismatch')\n", "RECONSTRUCT FAILED"),
            "tools/progress_report.py": ("raise SystemExit(1)\n", "PROGRESS CAPTURE FAILED"),
            "tests/test_ok.py": ("import unittest\nclass T(unittest.TestCase):\n"
                                 "    def test(self): self.fail()\n", "TESTS FAILED"),
        }
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        for name, (text, message) in checks.items():
            with self.subTest(name):
                (self.repo / name).write_text(text)
                r = self.land("subject", "body", "src/mine.cpp")
                self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
                self.assertIn(message, r.stdout)
                self.assert_nothing_committed()
                git(self.repo, "checkout", "--", ".")
                (self.repo / "src/mine.cpp").write_text("my edit\n")

    def test_needs_paths(self):
        r = self.land("subject", "body")
        self.assertEqual(r.returncode, 2)
        self.assertIn("usage", r.stdout)
        self.assert_nothing_committed()

    def test_unregistered_manifest_stops(self):
        (self.repo / "config/GMFE69/mine.json").write_text("{}\n")
        r = self.land("subject", "body", "config/GMFE69/mine.json")
        self.assertIn("UNREGISTERED", r.stdout)
        self.assert_nothing_committed()


if __name__ == "__main__":
    unittest.main()
