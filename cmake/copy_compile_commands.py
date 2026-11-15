import json
import pathlib
import sys

source = pathlib.Path(sys.argv[1])
destination = pathlib.Path(sys.argv[2])
root = str(pathlib.Path.cwd().resolve())

entries = json.loads(source.read_text())
for entry in entries:
    entry["directory"] = root

destination.write_text(json.dumps(entries, indent=2) + "\n")
