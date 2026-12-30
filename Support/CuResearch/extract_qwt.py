"""Extract the pinned bzip2 Qwt source with Python 3.12 on Windows."""
import sys
import tarfile
from pathlib import Path

archive, dest = map(Path, sys.argv[1:])
with tarfile.open(archive, "r:bz2") as stream:
    for entry in stream:
        root, sep, name = entry.name.partition("/")
        if root != "qwt-6.1.4" or not (entry.isfile() or entry.isdir()):
            raise ValueError(f"Unexpected Qwt entry {entry.name}")
        if sep and name:
            entry.name = name
            stream.extract(entry, dest, filter="data")
if not (dest / "src/src.pro").is_file():
    raise RuntimeError("Missing Qwt source")
