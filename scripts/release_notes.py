#!/usr/bin/env python3
"""Writes a release's notes to stdout, from .github/release-notes.md with its blanks filled in.

    scripts/release_notes.py PBW [TAG]

The version is read from the appinfo.json inside PBW, so the notes describe the app that was
built rather than what package.json says now, and the build stops with an error if the two
differ. What's new is that version's section of CHANGELOG.md, or else TAG's message (the commits
release.sh listed), or else the commits since the last release.
"""
import hashlib
import json
import re
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def fail(message):
    sys.exit(f"release_notes: {message}")


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, stdout=subprocess.PIPE, text=True, check=True).stdout.strip()


def built_version(pbw):
    with zipfile.ZipFile(pbw) as z:
        return json.loads(z.read("appinfo.json"))["versionLabel"]


def changelog_section(version):
    path = ROOT / "CHANGELOG.md"
    if not path.exists():
        return ""
    text = path.read_text()
    match = re.search(rf"^## {re.escape(version)}[ \t]*\n(.*?)(?=^## |\Z)", text, re.M | re.S)
    return match.group(1).strip() if match else ""


def whats_new(version, tag):
    section = changelog_section(version)
    if section:
        return section
    if tag:
        body = git("for-each-ref", f"refs/tags/{tag}", "--format=%(contents:body)")
        if body:
            print(f"release_notes: CHANGELOG.md has no '## {version}', so using {tag}'s commit list",
                  file=sys.stderr)
            return body
    last = subprocess.run(["git", "describe", "--tags", "--abbrev=0", "--match", "v[0-9]*"], cwd=ROOT,
                          stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True).stdout.strip()
    commits = git("log", "--format=- %s", f"{last}..HEAD" if last else "HEAD")
    print(f"release_notes: CHANGELOG.md has no '## {version}', so using the commits since {last or 'the start'}",
          file=sys.stderr)
    return "\n".join(line for line in commits.splitlines() if not line.startswith("- chore(release):"))


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    pbw = Path(sys.argv[1])
    tag = sys.argv[2] if len(sys.argv) == 3 else ""

    expected = json.loads((ROOT / "package.json").read_text())["version"]
    version = built_version(pbw)
    if version != expected:
        fail(f"the .pbw is version {version}, but package.json says {expected}")

    notes = (ROOT / ".github" / "release-notes.md").read_text()
    fills = {
        "{WHATS_NEW}": whats_new(version, tag),
        "{VERSION}": version,
        "{SHA256}": hashlib.sha256(pbw.read_bytes()).hexdigest(),
    }
    for blank, value in fills.items():
        notes = notes.replace(blank, value)
    print(notes, end="")


if __name__ == "__main__":
    main()
