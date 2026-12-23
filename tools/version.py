"""Check the release identity or prepare the next numerical SemVer."""
import argparse
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[1]
path = root / "VERSION"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("bump", nargs="?", choices=["major", "minor", "patch"])
parser.add_argument("--tag")
args = parser.parse_args()
version = path.read_text().strip()
if not re.fullmatch(r"(0|[1-9][0-9]*)(\.(0|[1-9][0-9]*)){2}", version):
    parser.error("Expected MAJOR.MINOR.PATCH without leading zeros")
if args.tag is not None and args.tag != "v" + version:
    parser.error("Tag does not match VERSION")
if args.bump:
    if args.tag is not None:
        parser.error("Check and bump separately")
    parts = list(map(int, version.split(".")))
    index = ["major", "minor", "patch"].index(args.bump)
    parts[index] += 1
    parts[index + 1:] = [0] * (2 - index)
    version = ".".join(map(str, parts))
    tags = subprocess.check_output(["git", "tag", "--list"], cwd=root, text=True)
    for tag in tags.splitlines():
        if re.fullmatch(r"v?[0-9]+\.[0-9]+\.[0-9]+", tag):
            if list(map(int, tag.lstrip("v").split("."))) >= parts:
                parser.error("Version must exceed " + tag)
    path.write_text(version + "\n", encoding="ascii")
print(version)
