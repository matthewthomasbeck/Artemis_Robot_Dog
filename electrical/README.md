## components

This folder holds one folder per device on the dog. Each folder carries the device note and the manufacturer manual, when the manufacturer publishes one. The note covers the supply voltage, the current draw, the pins in use, and the connector, and it is the working record of that device. `schematics/` wires these devices into the dog, and `spice/` reads the same notes when a circuit needs a check. `example/components/example_battery.txt` and `example/components/example_regulator.txt` are empty notes for the sample devices.

## schematics

This folder holds the wiring diagrams of the dog, as written sheets and as the QElectroTech project. The diagrams connect the devices named in `components/` and record which pin meets which wire. A device is added to a diagram after its note exists. `spice/` takes a fragment of a diagram and simulates that fragment under the circuit's name. `example/schematics/example.qet` is an empty diagram of the sample battery feeding the sample regulator.

## spice

This folder holds one simulation per circuit under study. Each file uses the ratings in `components/` and the connections in `schematics/` to check a claim such as voltage drop or current. Only circuits with a question to answer get a file, named after that circuit, so this folder is not a copy of `components/` or of `schematics/`. `example/spice/example_regulator.cir` is the empty simulation of the sample regulator, and the sample battery has no simulation of its own.
