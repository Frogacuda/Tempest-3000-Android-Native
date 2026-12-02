"""Compare uninterrupted, save/load, and fresh-process native continuations.

No game data is bundled. Pass a built native executable, local disc image and
an output directory. Each invocation creates a new run directory; never deletes
an existing user-data folder.
"""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("executable", type=Path)
parser.add_argument("image", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
root = args.output.resolve() / datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
root.mkdir(parents=True)
cases = [("play60", 60, 60, 900, 2801, 2950, 3200, 5),
         ("play120", 120, 60, 1800, 5001, 5200, 6400, 1),
         ("original", 60, 0, 600, 1251, 1320, 1400, 1),
         ("menu60", 60, 60, 900, 1001, 1200, 3200, 1)]
results = []
for name, hz, mode, limit, save, load, picture, slot in cases:
    hashes, images = {}, {}
    for route in ("plain", "saveload", "freshload"):
        folder = root / name / route
        folder.mkdir(parents=True)
        userdata = folder if route != "freshload" else root / name / "saveload"
        env = dict(os.environ, SDL_GPU_DRIVER="vulkan", TEMPEST_CHECK_LEVEL="8", TEMPEST_CHECK_PATTERN="3")
        command = [str(args.executable.resolve()), str(args.image.resolve()), "--logic-hz=120", "--check-combat",
                   f"--fine-check-limit={limit}", "--winsize=960x540", "--novsync", f"--userdata={userdata}",
                   "--set=crt=0", "--set=keep_high_scores=0", f"--set=native_high_framerate={mode}",
                   f"--set=native_update_hz={hz}", f"--set=state_slot={slot}", f"--winshot={picture}:{folder / 'picture.bmp'}",
                   f"--winshot={save}:{folder / 'savepoint.bmp'}"]
        if route == "saveload":
            command += [f"--statetest={save}:save", f"--statetest={load}:load"]
        elif route == "freshload":
            command += ["--statetest=10:load"]
        run = subprocess.run(command, env=env, capture_output=True, timeout=150,
                             creationflags=0x08000000 if os.name == "nt" else 0)
        text = (run.stdout + run.stderr).decode(errors="replace")
        (folder / "run.log").write_text(text)
        assert run.returncode == 0 and "Native flow stopped" not in text, text[-3000:]
        if route != "plain":
            assert "Native continuation resumed exactly" in text, text[-3000:]
        match = re.search(r"Native final memory ([0-9A-F]+)", text)
        assert match, text[-3000:]
        hashes[route] = match[1]
        images[route] = hashlib.sha256((folder / "picture.bmp").read_bytes()).hexdigest()
        print(name, route, hashes[route], images[route], flush=True)
    assert len(set(hashes.values())) == 1, (name, hashes)
    assert len(set(images.values())) == 1, (name, images)
    result = dict(case=name, updates=limit, internal_hz=hz, slot=slot, ram=hashes["plain"], image=images["plain"], passed=True)
    results.append(result)
    (root / "validation.json").write_text(json.dumps(results, indent=2))
print(root, flush=True)
