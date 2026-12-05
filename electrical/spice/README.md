## setup

This folder is edited in Qucs-S, which calls ngspice to run the simulation. Qucs-S is `/Applications/qucs-s.app` on the Intel Mac and `/Applications/qucs-s/AppRun` on Ubuntu, and ngspice is `/Applications/ngspice/bin/ngspice` on both. The ngspice path is entered in Qucs-S through Simulate, Simulators Settings, and Ngspice is the simulator selected at the top of the window. Each circuit lives in its own folder, with the `.sch` file and a `findings.md` for the values used and the result of the run. `actuator_power_rail/` is the two packs, the fuse, the switch, and the twelve EduLite05. `intelligence_power_rail/` is the Matek BEC at 5.2 V and the 3.3 V loads on the Pi and the Pico. There is no separate 3.3 V rail. The red wires of the NCS2, the Pico, and the CANable land on the BEC, and the LavMicro-U stays on a Pi USB port. `artemis_electrical_system/` is both rails on one diagram.

## method

Simulated circuits are designed under the assumption that the devices are opterating at their amperage ceilings; this is done so that should the robot stall or get pushed to its limit, that the robot will not catch fire and will instead just run out of power.

## TODO

* choose how the robot sees stairs so the model can be trained to walk up them. The current best option is the RealSense Depth Module D430 plus a Vision Processor D4 board, Amazon B0BSC5RVWT. It is not on a rail yet.
* add the real wire lengths to the actuator power rail and the intelligence power rail, including the pack-to-fuse lead and the series link between the packs
* raspberrypi peripherals (if possible)
* pico peripherals (if possible)
* actuator canable (if possible)

