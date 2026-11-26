#!/usr/bin/env python3
"""Gather an OCKM TRKR project and its samples into one folder, ready to copy
to the handheld.

    python3 tools/bundle-project.py "My pattern.trkr" build/knulli/ockmtrkr/projects

Projects store the Mac's absolute sample paths. The handheld finds samples by
file name in the project's folder, so this copies every sample next to the
project. Samples that aren't WAV (AIFF, FLAC, MP3...) are converted to WAV with
macOS's afconvert, keeping their names with a .wav ending.
"""
import json
import os
import shutil
import subprocess
import sys


def main():
    if len(sys.argv) != 3:
        print(__doc__.strip())
        return 2
    project_path, out_dir = sys.argv[1], sys.argv[2]
    with open(project_path, encoding="utf-8") as f:
        project = json.load(f)
    os.makedirs(out_dir, exist_ok=True)
    # Older projects end .trackermac; the copy always uses the current .trkr ending.
    project_name = os.path.splitext(os.path.basename(project_path))[0] + ".trkr"
    shutil.copy2(project_path, os.path.join(out_dir, project_name))

    copied, problems, names = 0, [], {}
    for index, inst in enumerate(project.get("instruments", []), start=1):
        path = inst.get("path") or ""
        if not path or inst.get("type", "sample") != "sample":
            continue
        name = os.path.basename(path)
        stem, ext = os.path.splitext(name)
        target_name = name if ext.lower() == ".wav" else stem + ".wav"
        if not os.path.isfile(path):
            problems.append(f"Instrument {index:02d}: {path} is missing on this Mac.")
            continue
        if target_name in names and names[target_name] != path:
            problems.append(f"Instrument {index:02d}: {name} has the same name as {names[target_name]}; the handheld can only find one of them.")
            continue
        names[target_name] = path
        target = os.path.join(out_dir, target_name)
        if ext.lower() == ".wav":
            shutil.copy2(path, target)
        else:
            subprocess.run(["afconvert", "-f", "WAVE", "-d", "LEI24", path, target], check=True)
        copied += 1

    print(f"Bundled {project_name} with {copied} sample(s) into {out_dir}")
    for p in problems:
        print("Warning:", p)
    return 0


if __name__ == "__main__":
    sys.exit(main())
