#!/usr/bin/env python3
"""Make OriScape.app self-contained on macOS.

Copies every Homebrew / build library the app depends on into
Contents/Resources/lib and rewrites the load paths so they resolve inside
the bundle. Run from the repository root:

    python3 distribution/macos/bundle.py OriScape.app
"""
import glob
import os
import shutil
import subprocess
import sys

APP = sys.argv[1]
HB = os.environ.get("HOMEBREW_PREFIX", "/opt/homebrew")
ROOT = os.getcwd()
LIB = os.path.join(APP, "Contents/Resources/lib")
os.makedirs(LIB, exist_ok=True)

SEARCH = [
    os.path.join(ROOT, "install/lib/inkscape"),
    os.path.join(ROOT, "install/lib"),
    os.path.join(ROOT, "build/lib"),
    os.path.join(HB, "lib"),
    os.path.join(HB, "opt/icu4c/lib"),
]


def deps(path):
    out = subprocess.run(["otool", "-L", path], capture_output=True, text=True).stdout.splitlines()[1:]
    return [line.strip().split(" (")[0] for line in out if line.strip()]


def find(name):
    for d in SEARCH:
        p = os.path.join(d, name)
        if os.path.exists(p):
            return os.path.realpath(p)
    return None


def wanted(dep):
    return dep.startswith(("/opt/homebrew", "/usr/local", "/Users/", "@rpath/", "@loader_path/", HB))


loaders = glob.glob(os.path.join(LIB, "gdk-pixbuf-2.0/2.10.0/loaders/*.so"))
queue = [os.path.join(APP, "Contents/MacOS/inkscape-bin")] + loaders
signed = list(queue)

while queue:
    f = queue.pop(0)
    for dep in deps(f):
        if not wanted(dep):
            continue
        name = os.path.basename(dep)
        if dep.startswith("/") and os.path.exists(dep) and not dep.startswith("/Users/"):
            src = os.path.realpath(dep)
        else:
            src = find(name)
        if not src:
            print("MISSING", dep, "needed by", os.path.basename(f))
            continue
        dest = os.path.join(LIB, name)
        newpath = "@executable_path/../Resources/lib/" + name
        if not os.path.exists(dest):
            shutil.copy(src, dest)
            os.chmod(dest, 0o755)
            subprocess.run(["install_name_tool", "-id", newpath, dest], capture_output=True)
            queue.append(dest)
            signed.append(dest)
            print("bundled", name)
        subprocess.run(["install_name_tool", "-change", dep, newpath, f], capture_output=True)

for f in signed:
    subprocess.run(["codesign", "--force", "--sign", "-", f], capture_output=True)

print("DONE", len(signed), "files")
