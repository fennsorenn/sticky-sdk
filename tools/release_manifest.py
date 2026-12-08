#!/usr/bin/env python3
"""Writes the manifest.json of an app release (read by the Sticky's app installer).

  release_manifest.py --id dice --version 1.0.0 --tag v1.0.0 \
      --name de=Würfel --name en=Dice \
      --file de=dist/dice-de.elf --file en=dist/dice-en.elf \
      --api 2 > dist/manifest.json

Each file is listed under its language with its name (as attached to the
release), size and SHA-256; the device picks the one matching its language.
"""
import argparse
import hashlib
import json
import os
import sys


def pairs(values, what):
    out = {}
    for v in values:
        if "=" not in v:
            sys.exit(f"--{what} wants LANG=VALUE, got {v!r}")
        lang, val = v.split("=", 1)
        out[lang] = val
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--id", required=True, help="stable app id, e.g. dice")
    ap.add_argument("--version", required=True, help="e.g. 1.0.0")
    ap.add_argument("--tag", required=True, help="the release tag, e.g. v1.0.0")
    ap.add_argument("--api", type=int, required=True, help="sticky_api version the app was built against")
    ap.add_argument("--name", action="append", default=[], help="LANG=display name")
    ap.add_argument("--file", action="append", default=[], help="LANG=path of the built ELF")
    a = ap.parse_args()

    files = {}
    for lang, path in pairs(a.file, "file").items():
        data = open(path, "rb").read()
        files[lang] = {
            "file": os.path.basename(path),
            "size": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
        }
    manifest = {
        "format": 1,
        "id": a.id,
        "version": a.version,
        "tag": a.tag,
        "api": a.api,
        "name": pairs(a.name, "name"),
        "files": files,
    }
    json.dump(manifest, sys.stdout, ensure_ascii=False, indent=2)
    sys.stdout.write("\n")


if __name__ == "__main__":
    main()
