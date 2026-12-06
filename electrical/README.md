## constraints

Two packs in series. Empty is 39.6 V, nominal is 44.4 V, and full is 50.4 V. At the 90 A working case the drop is about 0.2 V, so an actuator sees about 39.4 V empty and about 50.2 V full. Each EduLite05 is rated 48 V. It faults below 12 V and above 60 V.

Each actuator is held to 7.5 A from the battery. Twelve at that current are 90 A, which is the fuse. The actuator's own peak is 11 A of phase current. Twelve at that peak are 132 A, and the fuse opens.

The actuator output is torque at the shaft. The manual's peak is 6 N·m, and the firmware torque limit stops at 6 N·m. The rated point is 1.8 N·m at 100 rpm. The torque constant is 0.94 N·m per amp RMS of phase current. The 7.5 A figure is battery current, not that phase current. At 100 rpm, 6 N·m is 63 W. On an empty pack, 7.5 A is about 300 W into one actuator, and on a full pack it is about 380 W, so the 6 N·m peak still fits inside the battery limit at that speed. A force at the foot is that 6 N·m divided by the leg length. No-load speed is 430 rpm, ±10%, on the 48 V curve.

## components

This folder holds one folder per device on the dog. `wire/` is the wire on hand, not a device. Each folder carries `specifications.md` and the manufacturer manual, when the manufacturer publishes one. The note covers the supply voltage, the current draw, the pins in use, and the connector, and it is the working record of that device. `spice/` reads these notes when a circuit needs a check, and `schematics/` wires the same devices into the dog after that check.

## schematics

This folder holds the wiring diagrams of the dog, as written sheets and as the QElectroTech project. The diagrams connect the devices named in `components/` and record which pin meets which wire. A device is added to a diagram after its `specifications.md` exists. The sheet for a rail is drawn after the `spice/` run for that rail is recorded.

## spice

This folder holds one folder per circuit under study. Each folder has the Qucs-S circuit and a `findings.md` that records the values used and what the run showed. The circuit uses the ratings in `components/` to check a claim such as voltage drop or current. The actuator rail, the intelligence rail, and the combined system are recorded. The intelligence rail is the 5.2 V supply and the 3.3 V loads on the Pi and the Pico. Only circuits with a question to answer get a folder, so this folder is not a copy of `components/` or of `schematics/`.
