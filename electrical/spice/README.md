## setup

This folder is edited in Qucs-S, which calls ngspice to run the simulation. Qucs-S is `/Applications/qucs-s.app` on the Intel Mac and `/Applications/qucs-s/AppRun` on Ubuntu, and ngspice is `/Applications/ngspice/bin/ngspice` on both. The ngspice path is entered in Qucs-S through Simulate, Simulators Settings, and Ngspice is the simulator selected at the top of the window. Each circuit lives in its own folder, with the `.sch` file and a `findings.md` for the values used and the result of the run. `actuator_power_rail/` is the two packs, the fuse, the switch, and the twelve EduLite05. `intelligence_power_rail/` is the Matek BEC at 5.2 V and the 3.3 V loads on the Pi and the Pico. There is no separate 3.3 V rail. The red wires of the NCS2, the Pico, and the CANable land on the BEC, and these runs still have the LavMicro-U on a Pi USB port. The stair camera is chosen. It is the RealSense D430 on J2, with its red wire on the BEC, and the LavMicro-U leaves that socket. The circuits do not include that change yet. `artemis_electrical_system/` is both rails on one diagram.

## method

Simulated circuits are designed under the assumption that the devices are opterating at their amperage ceilings; this is done so that should the robot stall or get pushed to its limit, that the robot will not catch fire and will instead just run out of power.

## TODO

* add the RealSense Depth Module D430 plus a Vision Processor D4 board, Amazon B0BSC5RVWT, to the intelligence rail and the combined run. The stair camera is that bundle. It takes J2, the lower USB 3.0 socket, and the LavMicro-U comes off the dog. The red wire is cut and lands on the BEC at up to 0.7 A, with no diode. Drop the LavMicro-U's 0.1 A and raise `mateksys_bec_input` from 0.36 A to 0.44 A. The 5.2 V side becomes 3.274 A.
* add the real wire lengths to the actuator power rail and the intelligence power rail, including the pack-to-fuse lead and the series link between the packs
* raspberrypi peripherals (if possible)
* pico peripherals (if possible)
* actuator canable (if possible)

