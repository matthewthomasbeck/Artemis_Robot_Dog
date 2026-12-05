## components

This folder holds one folder per device on the dog. `wire/` is the wire on hand, not a device. Each folder carries `specifications.md` and the manufacturer manual, when the manufacturer publishes one. The note covers the supply voltage, the current draw, the pins in use, and the connector, and it is the working record of that device. `spice/` reads these notes when a circuit needs a check, and `schematics/` wires the same devices into the dog after that check.

## schematics

This folder holds the wiring diagrams of the dog, as written sheets and as the QElectroTech project. The diagrams connect the devices named in `components/` and record which pin meets which wire. A device is added to a diagram after its `specifications.md` exists. The sheet for a rail is drawn after the `spice/` run for that rail is recorded.

## spice

This folder holds one folder per circuit under study. Each folder has the Qucs-S circuit and a `findings.md` that records the values used and what the run showed. The circuit uses the ratings in `components/` to check a claim such as voltage drop or current. The actuator rail, the intelligence rail, and the combined system are recorded. The intelligence rail is the 5.2 V supply and the 3.3 V loads on the Pi and the Pico. Only circuits with a question to answer get a folder, so this folder is not a copy of `components/` or of `schematics/`.
