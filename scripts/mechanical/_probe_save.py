import os

import FreeCAD as App

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(REPO, "mechanical", "cad", "parts", "referenced")

doc = App.newDocument("ld19")
doc.Label = "ld19"
part = doc.addObject("App::Part", "ld19")
part.Label = "ld19"
body = doc.addObject("PartDesign::Body", "ld19_body")
body.Label = "ld19_body"
frame = doc.addObject("PartDesign::CoordinateSystem", "link_frame")
frame.Label = "link_frame"
frame.MapMode = "Deactivated"
body.addObject(frame)
part.addObject(body)
doc.recompute()
print("Type", repr(getattr(part, "Type", None)))
print("roots", [(o.Name, o.TypeId) for o in doc.RootObjects])
print("tip", body.Tip)
shape = body.Shape
print("solids", len(shape.Solids), "volume", shape.Volume)
path = os.path.join(OUT, "ld19.FCStd")
doc.saveAs(path)
App.closeDocument("ld19")

doc2 = App.openDocument(path)
part2 = doc2.getObject("ld19")
body2 = doc2.getObject("ld19_body")
frame2 = doc2.getObject("link_frame")
print("reopen", doc2.Name, doc2.Label)
print("part", part2.TypeId, part2.Name, list(o.Name for o in part2.Group))
print("body", body2.TypeId, list(o.Name for o in body2.Group), "tip", body2.Tip)
print("frame", frame2.TypeId, frame2.MapMode, frame2.Placement)
print("roots2", [(o.Name, o.TypeId) for o in doc2.RootObjects])
App.closeDocument(doc2.Name)
