#!/usr/bin/env python3
"""Import verified PSBBN assets from PSBBN_LUNA_Background_Port_v1.zip."""
from pathlib import Path
import argparse, zipfile, hashlib
NAMES=("psbbn_space0.tm2z","psbbn_space1.tm2z","psbbn_space2.tm2z","psbbn_cloud_pattern_0000.rawz")
def main():
 p=argparse.ArgumentParser();p.add_argument("archive");p.add_argument("--root",default=".");a=p.parse_args()
 root=Path(a.root).resolve();out=root/"assets"/"psbbn";out.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.archive) as z:
  data={}
  for name in NAMES:
   matches=[n for n in z.namelist() if Path(n).name==name]
   if len(matches)!=1:raise SystemExit(f"Expected exactly one {name}; found {len(matches)}")
   data[name]=z.read(matches[0])
 for name,payload in data.items():
  target=out/name;target.write_bytes(payload)
  print(f"OK {target.relative_to(root)}: {len(payload)} bytes SHA256={hashlib.sha256(payload).hexdigest()}")
 print("PSBBN assets imported. Reconfigure CMake before building.")
if __name__=="__main__":main()
