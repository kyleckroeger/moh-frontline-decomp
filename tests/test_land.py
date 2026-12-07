"""research/tools/land.sh commits only the caller's paths and the files the landing regenerates (decision (cr)).

Agents share one checkout, so another agent's modified, staged or untracked files must never ride along in a
landing. The test runs land.sh in a scratch repository whose tools/ are stand-ins for reconstruct, progress capture,
port_manifest and sync_docs.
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
FILES = ["README.md", "docs/Roadmap.md", "docs/Remaining.md", "docs/Game.md", "progress/GMFE69.snapshot.json",
         "progress/GMFE69.port_manifest.json", "config/GMFE69/project.json", "src/mine.cpp", "src/theirs.cpp",
         "research/log/autopilot.md", "research/notes/theirs.md", "research/tools/theirs.py"]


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
        tools.mkdir(parents=True, exist_ok=True)
        for name in ("land.sh", "commit_paths.sh"):
            shutil.copy(ROOT / "research/tools" / name, tools / name)
        git(self.repo, "init", "-q")
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-q", "-m", "base")
        self.lock = self.repo / "lock"
        self.lock.mkdir()
        (self.lock / "owner").write_text("tX 2026-12-07\n")
        # someone else's work in progress in the shared checkout, outside the build inputs (decision (cw) stops a
        # landing while src/, config/ or include/ hold other edits; see the Foreign* tests)
        (self.repo / "research/tools/theirs.py").write_text("their edit\n")
        (self.repo / "research/notes/theirs.md").write_text("staged by them\n")
        git(self.repo, "add", "research/notes/theirs.md")
        (self.repo / "research/notes/untracked.md").write_text("their new file\n")
        (self.repo / "scratch/loop12/theirs/probe.cpp").parent.mkdir(parents=True)
        (self.repo / "scratch/loop12/theirs/probe.cpp").write_text("probe\n")

    def tearDown(self):
        shutil.rmtree(self.repo)

    def land(self, *args):
        env = {**ENV, "LANDLOCK": str(self.lock), "LAND_TRAILERS": "Trailer: t"}
        return subprocess.run(["sh", "research/tools/land.sh", *args], cwd=self.repo, env=env,
                              capture_output=True, text=True)

    def committed(self):
        return sorted(git(self.repo, "show", "--name-only", "--format=", "HEAD").split())

    def assert_theirs_untouched(self):
        status = git(self.repo, "status", "--porcelain")
        for path in ("research/tools/theirs.py", "research/notes/theirs.md", "research/notes/untracked.md",
                     "scratch/"):
            self.assertIn(path, status)

    def test_only_own_and_regenerated_paths(self):
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("--agent", "tX", "--log", "log line", "subject", "body", "src/mine.cpp")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.committed(), ["README.md", "progress/GMFE69.port_manifest.json",
                                            "progress/GMFE69.snapshot.json", "research/log/autopilot.md",
                                            "src/mine.cpp"])
        self.assertIn("Trailer: t", git(self.repo, "log", "-1", "--format=%B"))
        self.assert_theirs_untouched()

    def test_patch_paths_are_own(self):
        (self.repo / "src/mine.cpp").write_text("patched\n")
        (self.repo / "src/new.cpp").write_text("new\n")
        git(self.repo, "add", "-N", "src/new.cpp")
        patch = self.repo / "lock" / "p.patch"
        patch.write_text(git(self.repo, "diff", "--", "src/mine.cpp", "src/new.cpp"))
        git(self.repo, "rm", "-q", "--cached", "src/new.cpp")
        (self.repo / "src/new.cpp").unlink()
        git(self.repo, "checkout", "--", "src/mine.cpp")
        r = self.land("--agent", "tX", "--patch", str(patch), "subject", "body")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.committed(), ["README.md", "progress/GMFE69.port_manifest.json",
                                            "progress/GMFE69.snapshot.json", "src/mine.cpp", "src/new.cpp"])
        self.assert_theirs_untouched()

    def test_patch_over_someone_elses_edit_stops(self):
        patch = self.repo / "lock" / "p.patch"
        patch.write_text("diff --git a/research/tools/theirs.py b/research/tools/theirs.py\n")
        r = self.land("--agent", "tX", "--patch", str(patch), "subject", "body")
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("ALREADY MODIFIED", r.stdout)

    def assert_foreign_stop(self, r, path):
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("OTHER EDITS IN src/ config/ include/", r.stdout)
        self.assertIn("  " + path + "\n", r.stdout)
        self.assertEqual(git(self.repo, "log", "--format=%s"), "base\n")

    def test_foreign_modified_src_stops(self):
        (self.repo / "src/theirs.cpp").write_text("their edit\n")
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("--agent", "tX", "--log", "log line", "subject", "body", "src/mine.cpp")
        self.assert_foreign_stop(r, "src/theirs.cpp")
        self.assertNotIn("src/mine.cpp\n", r.stdout)
        self.assertEqual((self.repo / "research/log/autopilot.md").read_text(), "research/log/autopilot.md\n")

    def test_foreign_check_stops_before_patch_applies(self):
        (self.repo / "include/theirs.h").parent.mkdir()
        (self.repo / "include/theirs.h").write_text("staged by them\n")
        git(self.repo, "add", "include/theirs.h")
        (self.repo / "src/mine.cpp").write_text("patched\n")
        patch = self.repo / "lock" / "p.patch"
        patch.write_text(git(self.repo, "diff", "--", "src/mine.cpp"))
        git(self.repo, "checkout", "--", "src/mine.cpp")
        r = self.land("--agent", "tX", "--patch", str(patch), "subject", "body")
        self.assert_foreign_stop(r, "include/theirs.h")
        self.assertEqual((self.repo / "src/mine.cpp").read_text(), "src/mine.cpp\n")

    def test_own_src_paths_proceed(self):
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        (self.repo / "src/theirs.cpp").unlink()
        (self.repo / "src/newdir").mkdir()
        (self.repo / "src/newdir/new.cpp").write_text("new\n")  # an untracked directory is listed file by file
        r = self.land("--agent", "tX", "subject", "body", "src/mine.cpp", "src/theirs.cpp", "src/newdir/new.cpp")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.committed(), ["README.md", "progress/GMFE69.port_manifest.json",
                                            "progress/GMFE69.snapshot.json", "src/mine.cpp", "src/newdir/new.cpp",
                                            "src/theirs.cpp"])
        self.assert_theirs_untouched()

    def test_foreign_untracked_manifest_stops(self):
        (self.repo / "config/GMFE69/probe_theirs.json").write_text("{}\n")
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("--agent", "tX", "subject", "body", "src/mine.cpp")
        self.assert_foreign_stop(r, "config/GMFE69/probe_theirs.json")

    def test_ignored_build_output_is_not_foreign(self):
        (self.repo / ".gitignore").write_text("build/\n")
        git(self.repo, "add", ".gitignore")
        git(self.repo, "commit", "-q", "-m", "base")
        (self.repo / "src/build").mkdir()
        (self.repo / "src/build/out.o").write_text("obj\n")
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("--agent", "tX", "subject", "body", "src/mine.cpp")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_regenerated_doc_with_their_edit_stops(self):
        (self.repo / "docs/Game.md").write_text("their table edit\n")
        (self.repo / "src/mine.cpp").write_text("my edit\n")
        r = self.land("--agent", "tX", "subject", "body", "src/mine.cpp")
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("GENERATED DOC ALREADY MODIFIED", r.stdout)
        self.assertEqual(git(self.repo, "log", "--format=%s"), "base\n")

    def test_needs_lock_and_paths(self):
        r = self.land("--agent", "other", "subject", "body", "src/mine.cpp")
        self.assertIn("LOCK NOT HELD", r.stdout)
        r = self.land("--agent", "tX", "subject", "body")
        self.assertIn("NO PATHS", r.stdout)
        self.assertEqual(git(self.repo, "log", "--format=%s"), "base\n")

    def test_unregistered_own_manifest_stops(self):
        (self.repo / "config/GMFE69/mine.json").write_text("{}\n")
        r = self.land("--agent", "tX", "subject", "body", "config/GMFE69/mine.json")
        self.assertIn("UNREGISTERED", r.stdout)


if __name__ == "__main__":
    unittest.main()
