#!/usr/bin/env python3
"""Export the pinned game tree, apply this port's patch series and write the asset headers.

OUTPUT/game        SwitchWaker's game/ (the decompilation with its native fixes) plus patches/tww,
                   with its empty bodies marked by mark_empty_functions.py
OUTPUT/assets      the decompilation's resource index enums (res/) and stub headers for the arrays
                   the game reads from main.dol and the RELs at start-up (no game data)
"""

import argparse
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "third_party/switchwaker/game"
DECOMP = ROOT / "third_party/tww"
STUBS = ROOT / "third_party/switchwaker/native/tools/gen_asset_stubs.py"
SERIES = ROOT / "patches/tww/series"
MARK = ROOT / "tools/mark_empty_functions.py"
MARKER = ".tww-port-prepared"


def git(cwd, *args):
    return subprocess.run(["git", "-C", str(cwd), *args], check=True, stdout=subprocess.PIPE, text=True).stdout


def patch_list():
    patches = []
    for line in SERIES.read_text().splitlines() if SERIES.exists() else []:
        name = line.strip()
        if not name or name.startswith("#"):
            continue
        patch = (SERIES.parent / name).resolve()
        if patch.parent != SERIES.parent.resolve() or patch.suffix != ".patch" or not patch.is_file():
            raise SystemExit(f"prepare_tww: invalid series entry {name}")
        patches.append(patch)
    return patches


def identity(patches):
    digest = hashlib.sha256()
    for repo in (GAME.parent, DECOMP):
        digest.update(git(repo, "rev-parse", "HEAD").encode())
    for path in [Path(__file__), STUBS, MARK, *patches]:
        digest.update(path.name.encode() + b"\0" + path.read_bytes())
    return digest.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--output", required=True, type=Path)
    args = ap.parse_args()
    output = args.output.resolve()
    if output == ROOT or ROOT / "third_party" in output.parents or output in ROOT.parents:
        raise SystemExit("prepare_tww: the output must be a build directory")
    for repo in (GAME.parent, DECOMP):
        if git(repo, "status", "--porcelain", "--untracked-files=no"):
            raise SystemExit(f"prepare_tww: {repo} must be pristine")
    patches = patch_list()
    stamp = identity(patches)
    marker = output / MARKER
    if marker.is_file() and marker.read_text() == stamp:
        return 0
    if output.exists():
        if not (output / MARKER).exists() and any(output.iterdir()):
            raise SystemExit(f"prepare_tww: {output} exists and was not made by this script")
        shutil.rmtree(output)
    (output / "game").mkdir(parents=True)
    for part in ("src", "include"):
        shutil.copytree(GAME / part, output / "game" / part, symlinks=True)
    for patch in patches:
        result = subprocess.run(
            ["patch", "-p1", "-s", "-f", "-N", "-d", str(output / "game"), "-i", str(patch)],
            capture_output=True,
            text=True,
        )
        if result.returncode:
            sys.stderr.write(result.stderr)
            raise SystemExit(f"prepare_tww: {patch.name} does not apply")
    subprocess.run([sys.executable, str(MARK), str(output / "game" / "src")], check=True)
    assets = output / "assets"
    shutil.copytree(DECOMP / "assets/GZLE01/res", assets / "res")
    subprocess.run(
        [sys.executable, str(STUBS), "--decomp", str(DECOMP), "--version", "GZLE01", "--out", str(assets)],
        check=True,
        stdout=subprocess.DEVNULL,
    )
    marker.write_text(stamp)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, subprocess.CalledProcessError) as error:
        sys.exit(f"prepare_tww: {error}")
