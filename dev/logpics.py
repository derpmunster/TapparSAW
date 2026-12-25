#!/usr/bin/env python3
"""Fetches the pictures that a GitHub job wrote into its log: python3 dev/logpics.py <job id> <folder>

A cloud workspace can download a job's log but not its artifacts. So the picture steps in .github/workflows/build.yml also print each PNG as
base64 between the lines "@@IMG <name>" and "@@END". The window itself, as a real Windows and a real Mac draw it: the looks "pictures" and "mac-pictures" of the workflow. Job ids: gh api repos/derpmunster/TapparSAW/actions/runs/<run id>/jobs
The rest of the log lands beside the pictures as log.txt.
"""
import base64, pathlib, re, subprocess, sys

job, folder = sys.argv[1], pathlib.Path(sys.argv[2])
folder.mkdir(parents=True, exist_ok=True)
log = subprocess.run(["gh", "api", f"repos/derpmunster/TapparSAW/actions/jobs/{job}/logs"], check=True, capture_output=True).stdout.decode("utf-8", "replace")
name, data, rest = None, [], []
for line in log.splitlines():
    line = re.sub(r"^\ufeff?\d{4}-\d\d-\d\dT[\d:.]+Z ?", "", line)
    if line.startswith("@@IMG "):
        name, data = pathlib.Path(line[6:].strip()).name, []
    elif line.startswith("@@END") and name:
        (folder / f"{name}.png").write_bytes(base64.b64decode("".join(data)))
        print(folder / f"{name}.png")
        name = None
    elif name:
        data.append(line.strip())
    else:
        rest.append(line)
(folder / "log.txt").write_text("\n".join(rest))
