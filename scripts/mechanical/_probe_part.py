import FreeCAD as App

doc = App.newDocument("probe")
part = doc.addObject("App::Part", "ld19")
body = doc.addObject("PartDesign::Body", "ld19_body")
print("PART", part.TypeId, "Origin", part.Origin)
print("BODY", body.TypeId, "Origin", body.Origin)
doc.recompute()
print("after part origin", part.Origin)
print("after body origin", body.Origin)
if body.Origin:
    print("body origin features", [(f.Name, f.TypeId, f.Label) for f in body.Origin.OriginFeatures])
if part.Origin:
    print("part origin features", [(f.Name, f.TypeId, f.Label) for f in part.Origin.OriginFeatures])
print("body tip", body.Tip)
lcs = doc.addObject("PartDesign::CoordinateSystem", "link_frame")
body.addObject(lcs)
part.addObject(body)
lcs.MapMode = "Deactivated"
doc.recompute()
print("lcs", lcs.Name, lcs.Label, lcs.MapMode, lcs.Placement)
print("part group", [(o.Name, o.TypeId) for o in part.Group])
print("body group", [(o.Name, o.TypeId) for o in body.Group])
App.closeDocument(doc.Name)
