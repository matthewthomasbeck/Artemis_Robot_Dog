import FreeCAD as App

trials = [
    "ld19",
    "pico_1.0",
    "mks_canable_2.0_pro",
    "o-130c-5000-6s1p-xt90",
    "bussmann_jjn-90",
]
for name in trials:
    try:
        doc = App.newDocument(name)
    except Exception as exc:
        print("NEW FAIL", name, type(exc).__name__, exc)
        continue
    print("DOC", repr(name), "->", repr(doc.Name), repr(doc.Label))
    try:
        obj = doc.addObject("App::Part", name)
        print("  PART", repr(obj.Name), repr(obj.Label))
    except Exception as exc:
        print("  PART FAIL", type(exc).__name__, exc)
    App.closeDocument(doc.Name)
