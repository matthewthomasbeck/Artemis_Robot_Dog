## setup

This folder is edited in Qucs-S, which calls ngspice to run the simulation. Qucs-S is `/Applications/qucs-s.app` on the Intel Mac and `/Applications/qucs-s/AppRun` on Ubuntu, and ngspice is `/Applications/ngspice/bin/ngspice` on both. The ngspice path is entered in Qucs-S through Simulate, Simulators Settings, and Ngspice is the simulator selected at the top of the window. Each circuit lives in its own folder, with the `.sch` file and a `findings.md` for the values used and the result of the run.

## method

Simulated circuits are designed under the assumption that the devices are opterating at their amperage ceilings; this is done so that should the robot stall or get pushed to its limit, that the robot will not catch fire and will instead just run out of power.

## TODO

* add wiring to actuator power rail
* 5v power rail
* move the red wire of the NCS2, the Pico, and the CANable onto the 5v rail. The LavMicro-U stays on a Pi USB port.
* 3.3v power rail
* raspberrypi peripherals (if possible)
* pico peripherals (if possible)
* actuator canable (if possible)

