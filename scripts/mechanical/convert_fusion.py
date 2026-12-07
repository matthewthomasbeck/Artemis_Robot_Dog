#!/usr/bin/env python3
"""Write a STEP file for each Fusion 360 part in files_to_convert.

FreeCAD cannot read a .f3d archive. cadmpeg
(https://github.com/cadmpeg/cadmpeg) reads the Shape Manager solid inside it
and writes STEP, which FreeCAD imports. The geometry is the solid. The Fusion
timeline does not come across. cadmpeg is Apache-2.0 and is downloaded
outside this repository.
"""
import hashlib
import platform
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
SOURCE = HERE / "files_to_convert"
OUTPUT = SOURCE / "step"
VERSION = "0.7.0"
RELEASE = f"https://github.com/cadmpeg/cadmpeg/releases/download/v{VERSION}"
ASSETS = {
    "arm64": (
        "cadmpeg-aarch64-apple-darwin",
        "618232988fa5d2e9b313486949dad4fdd9d9b4a4f90902fb7b0e2c4b4b107942",
    ),
    "x86_64": (
        "cadmpeg-x86_64-apple-darwin",
        "cc876831f0ee7ea19a3080a2bac6a8cbb0633d3b1f13ee87e2acf6c26a41c596",
    ),
}


def cadmpeg_binary():
    override = Path(sys.argv[1]) if len(sys.argv) > 1 else None
    if override is not None:
        if not override.is_file():
            raise SystemExit(f"cadmpeg was not found at {override}")
        return override
    env = shutil.which("cadmpeg")
    if env:
        return Path(env)
    machine = platform.machine()
    if machine not in ASSETS:
        raise SystemExit(f"no cadmpeg build is recorded for {machine}")
    asset, digest = ASSETS[machine]
    root = Path.home() / ".cache" / "artemis" / "cadmpeg"
    binary = root / asset / "cadmpeg"
    if binary.is_file():
        return binary
    root.mkdir(parents=True, exist_ok=True)
    archive = root / f"{asset}.tar.xz"
    urllib.request.urlretrieve(f"{RELEASE}/{asset}.tar.xz", archive)
    actual = hashlib.sha256(archive.read_bytes()).hexdigest()
    if actual != digest:
        archive.unlink()
        raise SystemExit("cadmpeg download did not match its published checksum")
    with tarfile.open(archive) as package:
        package.extractall(root)
    if not binary.is_file():
        raise SystemExit("cadmpeg archive did not contain the converter")
    return binary


def main():
    binary = cadmpeg_binary()
    parts = sorted(SOURCE.glob("*.f3d"))
    if not parts:
        raise SystemExit(f"no Fusion parts in {SOURCE}")
    OUTPUT.mkdir(parents=True, exist_ok=True)
    failures = 0
    for path in parts:
        destination = OUTPUT / f"{path.stem}.step"
        completed = subprocess.run(
            [
                str(binary),
                "convert",
                str(path),
                "-o",
                str(destination),
                "--reject-errors",
                "--reject-empty",
                "--force",
            ],
            capture_output=True,
            text=True,
        )
        report = f"{completed.stdout}\n{completed.stderr}"
        if completed.returncode != 0 or not destination.is_file():
            failures += 1
            detail = report.strip().splitlines()
            print(f"{path.name}: conversion failed", file=sys.stderr)
            for line in detail[-8:]:
                print(line, file=sys.stderr)
            continue
        bodies = next(
            (line.strip() for line in report.splitlines() if line.strip().startswith("bodies:")),
            "written",
        )
        print(f"{destination.name}: {bodies}")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
