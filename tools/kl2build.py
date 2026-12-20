#!/usr/bin/env python3
"""Local NTSC-U assembly baseline, independent of the function checker."""
import argparse
import os
import struct
import subprocess
import sys
from pathlib import Path

from kl2 import ELF, REPO, SYMBOLS, Fail
from kl2lib.toolchain import cache_dir

ROOT = REPO / "local" / "phase3a"
SPLIT = ROOT / "split"
BUILD = ROOT / "build"


def main(argv):
    if sys.platform == "win32":
        return subprocess.call(["wsl.exe", "--cd", str(REPO), "-e", "python3", "tools/kl2build.py", *argv])
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(required=True, dest="command")
    commands.add_parser("extract", help="split verified retail into local/phase3a/split")
    commands.add_parser("build", help="assemble, link and package from split alone")
    commands.add_parser("validate", help="check the raw link and final ELF against retail")
    diff = commands.add_parser("diff", help="compare a final ELF alone against retail")
    diff.add_argument("candidate", type=Path, nargs="?", default=BUILD / ELF.name)
    commands.add_parser("clean", help="remove only the five build outputs, keeping split and reports")
    prepare = commands.add_parser("prepare-gold", help="build or verify the pinned stage 3 linker")
    prepare.add_argument("--reader", action="store_true", help="use the qualified stage 7 symbol reader")
    prepare.add_argument("--out", required=True, type=Path, help="new build directory or verified cache")
    prepare.add_argument("--archive", type=Path, help="local binutils_2.42.orig.tar.xz instead of HTTPS")
    stage = commands.add_parser("stage3", help="experimental drawof Gold link, raw validation only")
    stage.add_argument("--gold", required=True, type=Path, help="ld.gold from prepare-gold")
    stage.add_argument("--check", required=True, type=Path, help="approved check --all --json report")
    stage.add_argument("--out", required=True, type=Path, help="fresh local/phase3b-research/stage3.*/run")
    trial = commands.add_parser("stage6", help="private single-object experiment")
    trial.add_argument("candidate", choices=["ab_access", "ht_bcommon", "ht_gblpara"])
    trial.add_argument("--gold", required=True, type=Path)
    trial.add_argument("--check", required=True, type=Path)
    trial.add_argument("--out", required=True, type=Path)
    args = parser.parse_args(argv)
    venv = cache_dir() / "venv"
    if Path(sys.prefix).resolve() != venv.resolve():
        python = venv / "bin" / "python"
        if not python.exists():
            raise Fail("run python3 tools/kl2.py setup first")
        os.execv(python, [str(python), __file__, *argv])
    from kl2lib import binary, rebuild
    try:
        if args.command == "prepare-gold":
            from kl2lib import gold
            gold.prepare(args.out, args.archive, reader=args.reader)
            return 0
        if args.command in ("stage3", "stage6"):
            from kl2lib import mixed
            mixed.run(REPO, args.gold, args.check, args.out, getattr(args, "candidate", None))
            return 0
        for folder in (SPLIT, BUILD):
            if folder.resolve() != folder:
                raise Fail(f"refusing redirected working directory {folder}")
        if args.command == "extract":
            rebuild.extract(ELF, SYMBOLS, SPLIT)
        elif args.command == "build":
            rebuild.build(SPLIT, BUILD)
        elif args.command == "clean":
            rebuild.clean(BUILD)
        elif args.command == "diff":
            path = str(args.candidate).replace("\\", "/")
            if path[1:3] == ":/":
                path = subprocess.check_output(["wslpath", "-u", path], text=True).strip()
            return rebuild.compare(ELF, Path(path).read_bytes())
        else:
            return rebuild.validate(ELF, BUILD)
    except (rebuild.LayoutError, subprocess.CalledProcessError) as e:
        print(f"kl2build: {e}", file=sys.stderr)
        return 1
    except (binary.BinaryError, ValueError, TypeError, struct.error) as e:
        raise Fail(str(e)) from e
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except (Fail, OSError) as e:
        print(f"kl2build: {e}", file=sys.stderr)
        sys.exit(2)
