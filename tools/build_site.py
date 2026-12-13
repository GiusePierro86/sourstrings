"""Builds web/index.html (effect list from Source/Effects.h) and the download zip."""
import json, re, sys, zipfile, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
repo = sys.argv[1] if len(sys.argv) > 1 else "https://github.com"
src = (root / "Source/Effects.h").read_text()
start = src.index("names[kNumArchetypes][kNumTiers] = {")
block = src[start:src.index("};", start)]
arch = [re.findall(r'"([^"]+)"', r) for r in re.findall(r"\{([^{}]*)\}", block)]
assert len(arch) == 27 and all(len(a) == 4 for a in arch)
fx = [{"n": i + 1, "name": arch[i % 27][i // 27], "tier": i // 27} for i in range(108)]
html = (root / "web/template.html").read_text(encoding="utf-8").replace("__FX__", json.dumps(fx)).replace("__REPO__", repo)
(root / "web/index.html").write_text(html, encoding="utf-8")

art = root / "build/Sourstrings_artefacts/Release"
out = root / "web/downloads"; out.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(out / "Sourstrings-win64.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for f in (art / "VST3/Sourstrings.vst3").rglob("*"):
        if f.is_file(): z.write(f, "Sourstrings/" + str(f.relative_to(art / "VST3")).replace("\\", "/"))
    z.write(art / "Standalone/Sourstrings.exe", "Sourstrings/Sourstrings.exe")
    z.write(root / "install.ps1", "Sourstrings/install.ps1")
print("site + zip built:", (out / "Sourstrings-win64.zip").stat().st_size // 1024, "KB")
