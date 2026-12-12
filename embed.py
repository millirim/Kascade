"""Embed the original KDE SVG frames and their hotspot/animation metadata."""
import json
from pathlib import Path
import sys

root = Path(__file__).parent / "art"
roles = {
    "default": 32512, "text": 32513, "wait": 32514, "crosshair": 32515,
    "center_ptr": 32516, "size_fdiag": 32642, "size_bdiag": 32643,
    "size_hor": 32644, "size_ver": 32645, "all-scroll": 32646,
    "not-allowed": 32648, "pointer": 32649, "progress": 32650,
    "help": 32651, "pencil": 32631,
}
with Path(sys.argv[1]).open("w", encoding="utf-8") as out:
    for name, role in roles.items():
        frames = json.loads((root / name / "metadata.json").read_bytes())
        for frame in frames:
            svg = (root / name / frame["filename"]).read_text(encoding="utf-8")
            assert ')KDESVG"' not in svg
            print(f'{{1, {role}, {frame["hotspot_x"]}, {frame["hotspot_y"]}, '
                  f'{frame.get("delay", 0)}, R"KDESVG({svg})KDESVG"}},', file=out)
    for family, folder in [(2,"breeze-light"),(3,"adwaita"),(4,"macos"),(6,"windows")]:
        base = root.parent / "themes" / folder
        for role, frames in json.loads((base / "frames.json").read_bytes()).items():
            for filename, x, y, delay in frames:
                svg = (base / filename).read_text(encoding="utf-8")
                assert ')KDESVG"' not in svg
                print(f'{{{family},{role},{x},{y},{delay},R"KDESVG({svg})KDESVG"}},', file=out)
