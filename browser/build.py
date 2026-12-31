"""Rebuild the standalone web player without editing the hardware sources."""
from pathlib import Path
import base64, os, shutil, subprocess, sys, tempfile

here = Path(__file__).resolve().parent
source = here.parent / "source"
base = Path(os.environ["FM1_BASE"])
output = here.parent / "docs" / "index.html"

def encode(path):
    return base64.b64encode(path.read_bytes()).decode("ascii")

with tempfile.TemporaryDirectory() as scratch:
    app = Path(scratch) / "app"
    shutil.copytree(source / "app", app, ignore=shutil.ignore_patterns("build", "web", "__pycache__", ".DS_Store"))
    # Tap the very same X/Y pairs used by the LCD, before volume and integer rounding.
    beam = app / "beam.c"
    key = "vp_trace[j][0]="
    code = beam.read_text()
    if code.count(key) != 1:
        raise ValueError("Review the X/Y trace hook after beam changes")
    beam.write_text(code.replace('#include "beam.h"', '#include "beam.h"\nfloat web_xy[VP_TRACE][2];')
                    .replace(key, 'web_xy[j][0]=x; web_xy[j][1]=y;\n            ' + key))
    with (app / "app.c").open("a") as f:
        f.write("\n" + (here / "monitor.inc").read_text())
    subprocess.run([sys.executable, str(base / "tools/build.py"), str(app), "--web"], check=True)
    wasm = encode(app / "build/emu/app.wasm")

notices = [(source/"licenses"/name).read_text() for name in ("LICENSE", "NOTICE", "Barlow-OFL.txt")]
notices.append((here/"Emscripten-LICENSE.txt").read_text())
assets = {
    "__CSS__": (here/"style.css").read_text(),
    "__APP__": (here/"engine.js").read_text() + "\n" + (here/"panel.js").read_text(),
    "__PANEL__": (base/"web/fm1panel.js").read_text(),
    "__FONT__": encode(base/"assets/fonts/BarlowSemiCondensed-SemiBold.ttf"),
    "__WASM__": wasm,
    "__NOTICES__": "\n".join(notices).replace("--", "- -"),
}
html = (here/"index.html").read_text()
for marker, value in assets.items():
    if html.count(marker) != 1:
        raise ValueError(marker)
    html = html.replace(marker, value)
output.parent.mkdir(exist_ok=True)
(output.parent/".nojekyll").touch()
output.write_text(html)
print(output.name, output.stat().st_size, "bytes")
