"""Run with python tools/test_version.py. Never writes the real VERSION."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


class VersionTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        (self.root / "tools").mkdir()
        shutil.copy(Path(__file__).with_name("version.py"), self.root / "tools")
        subprocess.run(["git", "init", "-q"], cwd=self.root, check=True)
        self.path = self.root / "VERSION"
        self.path.write_text("0.9.4\n")

    def invoke(self, *args, valid=True):
        result = subprocess.run(
            [sys.executable, "tools/version.py", *args],
            cwd=self.root, text=True, capture_output=True,
        )
        self.assertEqual(result.returncode, 0 if valid else 2, result.stderr)
        return self.path.read_text().strip()

    def test_components(self):
        self.assertEqual(self.invoke("patch"), "0.9.5")
        self.assertEqual(self.invoke("minor"), "0.10.0")
        self.assertEqual(self.invoke("major"), "1.0.0")

    def test_validation(self):
        self.invoke("--tag", "v0.9.4")
        self.invoke("--tag", "v0.9.5", valid=False)
        self.invoke("--tag", "v0.9.4", "minor", valid=False)
        for bad in ["0.9", "0.9.04", "1.2.3-beta", "x.y.z"]:
            self.path.write_text(bad)
            self.invoke(valid=False)

    def test_published_version(self):
        subprocess.run(["git", "add", "VERSION"], cwd=self.root, check=True)
        subprocess.run(
            ["git", "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
             "commit", "-qm", "test: create version fixture"],
            cwd=self.root, check=True,
        )
        subprocess.run(["git", "tag", "v0.10.0"], cwd=self.root, check=True)
        self.assertEqual(self.invoke("minor", valid=False), "0.9.4")
        self.assertEqual(self.invoke("patch", valid=False), "0.9.4")


if __name__ == "__main__":
    unittest.main()
