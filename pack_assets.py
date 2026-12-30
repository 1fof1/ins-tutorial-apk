#!/usr/bin/env python3
"""Assemble the minimal srceng data directory for the Insurgency tutorial build."""

import argparse
import glob
import os
import shutil
import sys

DEFAULT_SRC = r"E:\SteamLibrary\steamapps\common\insurgency2"
HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_OUT = os.path.join(HERE, "dist", "srceng")

VPK_PREFIXES = (
    "insurgency_materials",
    "insurgency_misc",
    "insurgency_models",
    "insurgency_particles",
    "insurgency_sound",
)

SLIM_PLATFORM_DIRS = ("shaders", "resource", "materials", "vgui", "config")
DRY_RUN = False


def copy_file(src, dst):
    size = os.path.getsize(src)
    if not DRY_RUN:
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(src, dst)
    return size


def copy_tree(src, dst, only_dirs=None):
    total = 0
    for root, dirs, files in os.walk(src):
        rel = os.path.relpath(root, src)
        if only_dirs and rel != "." and rel.split(os.sep)[0] not in only_dirs:
            dirs[:] = []
            continue
        for name in files:
            total += copy_file(os.path.join(root, name), os.path.join(dst, rel, name))
    return total


def dir_size(path):
    total = 0
    for root, _, files in os.walk(path):
        for name in files:
            try:
                total += os.path.getsize(os.path.join(root, name))
            except OSError:
                pass
    return total


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", default=DEFAULT_SRC, help="Insurgency 2014/Beta install root")
    ap.add_argument("--out", default=DEFAULT_OUT, help="Output srceng root")
    ap.add_argument("--slim", action="store_true", help="Copy only essential platform subdirectories")
    ap.add_argument("--all-maps", action="store_true", help="Copy all BSP/NAV instead of training only")
    ap.add_argument("--dry-run", action="store_true", help="Resolve and measure files without copying")
    args = ap.parse_args()

    global DRY_RUN
    DRY_RUN = args.dry_run

    src = os.path.abspath(args.src)
    out = os.path.abspath(args.out)
    game_src = os.path.join(src, "insurgency")
    platform_src = os.path.join(src, "platform")

    if not os.path.isfile(os.path.join(game_src, "gameinfo.txt")):
        print("ERROR: gameinfo.txt not found under " + game_src, file=sys.stderr)
        return 1

    print("Source:", src)
    print("Output:", out)

    if not DRY_RUN:
        for sub in ("bin", "cfg", "custom", "maps"):
            os.makedirs(os.path.join(out, "insurgency", sub), exist_ok=True)

    copied = 0

    if args.all_maps:
        for pattern in ("*.bsp", "*.nav"):
            for path in glob.glob(os.path.join(game_src, "maps", pattern)):
                copied += copy_file(path, os.path.join(out, "insurgency", "maps", os.path.basename(path)))
    else:
        for name in ("training.bsp", "training.nav"):
            path = os.path.join(game_src, "maps", name)
            if os.path.isfile(path):
                copied += copy_file(path, os.path.join(out, "insurgency", "maps", name))
            else:
                print("WARNING: missing map " + path, file=sys.stderr)

    for prefix in VPK_PREFIXES:
        for path in sorted(glob.glob(os.path.join(game_src, prefix + "*.vpk"))):
            copied += copy_file(path, os.path.join(out, "insurgency", os.path.basename(path)))

    copied += copy_tree(platform_src, os.path.join(out, "platform"),
                        SLIM_PLATFORM_DIRS if args.slim else None)

    fgd = os.path.join(src, "bin", "insurgency.fgd")
    if os.path.isfile(fgd):
        copied += copy_file(fgd, os.path.join(out, "insurgency", "insurgency.fgd"))

    dxsupport = os.path.join(src, "bin", "dxsupport.cfg")
    if os.path.isfile(dxsupport):
        copied += copy_file(dxsupport, os.path.join(out, "dxsupport.cfg"))

    copied += copy_file(os.path.join(HERE, "assets", "gameinfo.txt"),
                        os.path.join(out, "insurgency", "gameinfo.txt"))
    copied += copy_file(os.path.join(HERE, "assets", "scripts", "HudLayout.res"),
                        os.path.join(out, "insurgency", "custom", "scripts", "HudLayout.res"))
    copied += copy_file(os.path.join(HERE, "assets", "cfg", "ins_tutorial.cfg"),
                        os.path.join(out, "insurgency", "cfg", "ins_tutorial.cfg"))

    print("Copied %.2f GB into %s" % (copied / 1024.0 ** 3, out))
    print("Next: build_android.sh installs libengine.so / libclient.so / libserver.so / libSDL2.so / libtogl.so")
    print("Launch: -game insurgency +map training +exec ins_tutorial.cfg")
    return 0


if __name__ == "__main__":
    sys.exit(main())
