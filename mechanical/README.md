## cad

This folder holds the editable models of the dog. `parts/` contains one file per part, and `assemblies/` fastens those parts into each link, the group of parts that move together, and into one assembly of the whole dog. `printing/` mirrors `parts/`, with one print file of the same name for every part. `description/` is built from `assemblies/`, where each link's mesh and mass come from the parts and hardware that move together. That layout is shown with empty files under `example/cad/`: `example_parent_shell` and `example_parent_cover` belong to the `example_parent` assembly, `example_child_link` belongs to the `example_child` assembly, and `example_dog` assembles those two links.

## printing

This folder mirrors `cad/parts/`. Each print file carries the same name as its part, and a change to a part is reflected in that matching print file. Files stay grouped by part because one link in `description/` is often several printed parts fastened to a motor. The meshes in `description/` are a separate export of those assembled links, in each link's frame, so the printer keeps its own per-part copies. Those same three part names reappear as empty print files under `example/printing/`: `example_parent_shell.stl`, `example_parent_cover.stl`, and `example_child_link.stl`.

## description

This folder is the model of the dog that ROS 2 and Isaac Sim load. It follows the link structure of `cad/assemblies/`. `urdf/artemis.urdf` names each link, joint, and mass, and `meshes/` holds one visual mesh and one collision mesh per link, exported from that link's assembly. These meshes are posed in each link's frame, while `printing/` remains the mirror of `cad/parts/` for the printer. Isaac Sim generates its USD from `artemis.urdf`. `example/description/urdf/example.urdf` joins link `example_parent` to link `example_child`, and `example/description/meshes/visual/` and `example/description/meshes/collision/` each hold an empty `example_parent.stl` and `example_child.stl` for those links.
