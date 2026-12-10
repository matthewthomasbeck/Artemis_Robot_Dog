import os

import FreeCAD as App

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(REPO, "mechanical", "cad", "parts", "referenced")

SLUGS = [
    "ld19",
    "tfluna",
    "mlx90640",
    "b003503",
    "realsense_d430",
    "mpu6050",
    "raspberrypi_4b",
    "pico_1.0",
    "mateksys_bec_12s_pro",
    "movidius_ncs2",
    "ads1115",
    "mks_canable_2.0_pro",
    "o-130c-5000-6s1p-xt90",
    "bussmann_jjn-90",
    "flipsky_antispark_switch_pro_v3",
    "edulite05",
    "fsr402",
]


def ident_for(slug: str) -> str:
    return slug.replace("-", "_").replace(".", "_")


def make_part(slug: str) -> None:
    ident = ident_for(slug)
    doc = App.newDocument(ident)
    doc.Label = ident
    doc.Comment = (
        "Bought part "
        + slug
        + ". The solid goes in "
        + ident
        + "_body. link_frame is the origin the assembly and RobotCAD attach to."
    )
    part = doc.addObject("App::Part", ident)
    part.Label = ident
    part.Type = "Part"
    body = doc.addObject("PartDesign::Body", ident + "_body")
    body.Label = ident + "_body"
    frame = doc.addObject("PartDesign::CoordinateSystem", "link_frame")
    frame.Label = "link_frame"
    frame.MapMode = "Deactivated"
    body.addObject(frame)
    part.addObject(body)
    doc.recompute()
    if body.Tip is not None:
        raise RuntimeError(slug + " body is not empty")
    if [obj.Name for obj in doc.RootObjects] != [ident]:
        raise RuntimeError(slug + " root is not the part")
    path = os.path.join(OUT, slug + ".FCStd")
    doc.saveAs(str(path))
    App.closeDocument(doc.Name)


def check_part(slug: str) -> None:
    ident = ident_for(slug)
    path = os.path.join(OUT, slug + ".FCStd")
    doc = App.openDocument(str(path))
    part = doc.getObject(ident)
    body = doc.getObject(ident + "_body")
    frame = doc.getObject("link_frame")
    problems = []
    if doc.Name != ident:
        problems.append("doc name " + doc.Name)
    if part is None or part.TypeId != "App::Part" or part.Label != ident or part.Type != "Part":
        problems.append("part")
    if body is None or body.TypeId != "PartDesign::Body" or body.Label != ident + "_body":
        problems.append("body")
    if frame is None or frame.TypeId != "PartDesign::CoordinateSystem":
        problems.append("frame type")
    if frame is not None and frame.MapMode != "Deactivated":
        problems.append("frame map " + str(frame.MapMode))
    if frame is not None and frame.Placement.Base.Length != 0:
        problems.append("frame moved")
    if body is not None and part is not None and body not in part.Group:
        problems.append("body not in part")
    if frame is not None and body is not None and frame not in body.Group:
        problems.append("frame not in body")
    if body is not None and body.Tip is not None:
        problems.append("body has a tip")
    if [obj.Name for obj in doc.RootObjects] != [ident]:
        problems.append("roots " + str([obj.Name for obj in doc.RootObjects]))
    if not doc.Comment.startswith("Bought part " + slug):
        problems.append("comment")
    if problems:
        raise RuntimeError(slug + ": " + ", ".join(problems))
    print("ok", slug, ident)
    App.closeDocument(doc.Name)


for slug in SLUGS:
    make_part(slug)

for slug in SLUGS:
    check_part(slug)

print("count", len(SLUGS))
