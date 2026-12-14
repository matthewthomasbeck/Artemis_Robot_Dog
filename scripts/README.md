## embedded

This folder holds scripts for the robot. They serve `embedded/pi/`, `embedded/onboard/`, and `embedded/firmware/`, and they stay here so the software that runs on the Pi and the Pico stays in `embedded/`.

## inference

This folder holds scripts for the desktop. They serve `inference/`, where model(s) can optionally run, and they stay here so that folder stays the models themselves.

## simulation

This folder holds scripts for training and export. They serve `simulation/`, including the Isaac Lab task and the policy the Pi loads, and they stay here so `simulation/` stays the trainer and the exported policy.

## mechanical

This folder holds scripts for the mechanical record. They serve `mechanical/`, including the leg diagrams drawn from the robot-dog descriptions, and they stay here so `mechanical/` stays the drawings and the specifications.

## relationships

Each folder is named for the system its scripts serve. A script that flashes the Pico, launches a training run, or starts a desktop model lives under that system's name here, and the system folder keeps the software those scripts act on.
