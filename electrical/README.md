## components

This folder holds one folder per device on the dog. Each folder carries `specifications.md` and the manufacturer manual, when the manufacturer publishes one. The note covers the supply voltage, the current draw, the pins in use, and the connector, and it is the working record of that device. `schematics/` wires these devices into the dog, and `spice/` reads the same notes when a circuit needs a check.

## schematics

This folder holds the wiring diagrams of the dog, as written sheets and as the QElectroTech project. The diagrams connect the devices named in `components/` and record which pin meets which wire. A device is added to a diagram after its `specifications.md` exists. `spice/` takes a fragment of a diagram and simulates that fragment under the circuit's name.

## spice

This folder holds one folder per circuit under study. Each folder has the Qucs-S circuit and a `findings.md` that records the values used and what the run showed. The circuit uses the ratings in `components/` and the connections in `schematics/` to check a claim such as voltage drop or current. Only circuits with a question to answer get a folder, so this folder is not a copy of `components/` or of `schematics/`.
