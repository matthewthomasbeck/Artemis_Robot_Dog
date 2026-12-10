#!/usr/bin/env python3
"""Write a FreeCAD-readable file for each SolidWorks part in files_to_convert.

OpenSW (https://github.com/cehaho/OpenSW) reads the file. Its own converter
follows Config-0-Partition, and these RealSense parts keep an empty partition
there. The solid is in FeatureBodies/LocalBodies. This script writes that
body to STEP. When the STEP writer meets a surface it cannot translate, the
SolidWorks display mesh is written as an STL in millimetres instead. OpenSW
is AGPL-3.0 and is cloned outside this repository.
"""
import os
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SOURCE = HERE / "files_to_convert"
OUTPUT = SOURCE / "step"
FREECAD_PYTHON = Path("/Applications/FreeCAD.app/Contents/Resources/bin/python")
OPENSW_URL = "https://github.com/cehaho/OpenSW.git"


def relaunch_with_freecad():
    if sys.version_info >= (3, 10):
        return
    if not FREECAD_PYTHON.is_file():
        raise SystemExit("OpenSW needs Python 3.10 or newer, and FreeCAD's Python was not found.")
    env = os.environ.copy()
    for key in ("__PYVENV_LAUNCHER__", "PYTHONHOME", "PYTHONPATH", "PYTHONEXECUTABLE"):
        env.pop(key, None)
    completed = subprocess.run(
        [str(FREECAD_PYTHON), str(Path(__file__).resolve()), *sys.argv[1:]],
        env=env,
    )
    raise SystemExit(completed.returncode)


def opensw_root():
    candidates = []
    if os.environ.get("OPENSW_SRC"):
        candidates.append(Path(os.environ["OPENSW_SRC"]))
    candidates.append(Path("/tmp/OpenSW"))
    candidates.append(Path.home() / ".cache" / "artemis" / "OpenSW")
    for candidate in candidates:
        if (candidate / "src" / "sldprt").is_dir():
            return candidate
    destination = candidates[-1]
    destination.parent.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(["git", "clone", "--depth", "1", OPENSW_URL, str(destination)])
    return destination


def local_bodies(path, carve, read_binary_transmit):
    from sldprt.container import open_container

    container = open_container(path)
    blob = next(
        (item for item in container.blobs if item.name.endswith("FeatureBodies/LocalBodies")),
        None,
    )
    if blob is None:
        raise RuntimeError("no FeatureBodies/LocalBodies stream")
    region = next(
        (item for item in carve(blob.data, scan_bare=True) if item.data.startswith(b"PS")),
        None,
    )
    if region is None:
        raise RuntimeError("LocalBodies has no Parasolid solid")
    return read_binary_transmit(region.data)


def _normal(a, b, c):
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
    length = (nx * nx + ny * ny + nz * nz) ** 0.5
    if length == 0:
        return 0.0, 0.0, 0.0
    return nx / length, ny / length, nz / length


def write_stl(path, destination):
    from sldprt.assembly import _faces
    from sldprt.container import open_container

    container = open_container(path)
    blob = next((item for item in container.blobs if item.name == "Contents/DisplayLists"), None)
    if blob is None:
        raise RuntimeError("no display mesh")
    triangles = [tri for block in _faces(blob.data, 0, len(blob.data)) for tri in block]
    if not triangles:
        raise RuntimeError("display mesh was empty")
    out = bytearray(b"SolidWorks display mesh, millimetres".ljust(80, b"\0"))
    out += struct.pack("<I", len(triangles))
    for tri in triangles:
        points = tuple((x * 1000.0, y * 1000.0, z * 1000.0) for x, y, z in tri)
        out += struct.pack("<3f", *_normal(*points))
        for point in points:
            out += struct.pack("<3f", *point)
        out += struct.pack("<H", 0)
    destination.write_bytes(out)
    return len(triangles)


def convert(path, destination, schema_root):
    from sldprt.parasolid import carve, read_binary_transmit
    from sldprt.step import write_step
    from sldprt.xt.binary import parse_nodes
    from sldprt.xt.model import build
    from sldprt.xt.schema import resolve_schemas

    transmit = local_bodies(path, carve, read_binary_transmit)
    base, current = resolve_schemas(schema_root, transmit.base_schema, transmit.schema_key)
    nodes, _layouts = parse_nodes(
        transmit.data, transmit.body_offset, base, current=current
    )
    model = build(nodes)
    report = write_step(model, destination, name=path.stem[:40])
    return report


def main():
    relaunch_with_freecad()

    root = opensw_root()
    sys.path.insert(0, str(root / "src"))
    schema_root = root / "schemas"
    parts = sorted(SOURCE.glob("*.SLDPRT"))
    if not parts:
        raise SystemExit(f"no SolidWorks parts in {SOURCE}")
    OUTPUT.mkdir(parents=True, exist_ok=True)
    from sldprt.step import StepError

    failures = 0
    for path in parts:
        step_path = OUTPUT / (path.stem + ".step")
        try:
            report = convert(path, step_path, schema_root)
        except StepError as error:
            mesh_path = OUTPUT / (path.stem + ".stl")
            try:
                count = write_stl(path, mesh_path)
            except Exception as mesh_error:
                failures += 1
                print(f"{path.name}: {error}", file=sys.stderr)
                print(f"{path.name}: mesh {type(mesh_error).__name__}: {mesh_error}", file=sys.stderr)
                continue
            print(f"{mesh_path.name}: display mesh, {count} triangles")
            continue
        except Exception as error:
            failures += 1
            print(f"{path.name}: {type(error).__name__}: {error}", file=sys.stderr)
            continue
        print(f"{step_path.name}: {report.bodies} bodies, {report.faces} faces")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
