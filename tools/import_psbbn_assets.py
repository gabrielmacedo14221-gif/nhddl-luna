#!/usr/bin/env python3
"""Import verified PSBBN assets from the previous ZIP or extracted asset folder."""
from pathlib import Path
import argparse
import hashlib
import shutil
import zipfile

NAMES = (
    "psbbn_space0.tm2z",
    "psbbn_space1.tm2z",
    "psbbn_space2.tm2z",
    "psbbn_cloud_pattern_0000.rawz",
)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", help="PSBBN port ZIP or folder containing the four assets")
    parser.add_argument("--root", default=".", help="LUNA repository root")
    args = parser.parse_args()

    root = Path(args.root).resolve()
    source = Path(args.source).expanduser().resolve()
    output = root / "assets" / "psbbn"
    output.mkdir(parents=True, exist_ok=True)

    if source.is_dir():
        payloads = {}
        for name in NAMES:
            matches = list(source.rglob(name))
            if len(matches) != 1:
                raise SystemExit(f"Expected exactly one {name} under {source}; found {len(matches)}")
            payloads[name] = matches[0].read_bytes()
    elif source.is_file() and zipfile.is_zipfile(source):
        with zipfile.ZipFile(source) as archive:
            payloads = {}
            for name in NAMES:
                matches = [entry for entry in archive.namelist() if Path(entry).name == name]
                if len(matches) != 1:
                    raise SystemExit(f"Expected exactly one {name} in archive; found {len(matches)}")
                payloads[name] = archive.read(matches[0])
    else:
        raise SystemExit(f"Source is not a directory or ZIP archive: {source}")

    for name, payload in payloads.items():
        target = output / name
        target.write_bytes(payload)
        digest = hashlib.sha256(payload).hexdigest()
        print(f"OK {target.relative_to(root)}: {len(payload)} bytes SHA256={digest}")
    print("PSBBN assets imported. Re-run CMake configuration before building.")

if __name__ == "__main__":
    main()
