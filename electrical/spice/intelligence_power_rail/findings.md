# Findings

## Circuit

Pack 1 + → Bussmann JJN-90 fuse → Flipsky Antispark Switch Pro V3 → 10 AWG wire → Matek BEC12S-PRO IN. The BEC holds OUT at 5.2 V. OUT feeds the Pi, the LD19, the NCS2, the Pico, and the LavMicro-U directly, and it feeds the TF-Luna and the CANable through a series diode. The return wire goes back to pack 2 −.

The Pi's 3.3 V pin feeds the Arducam and the MLX90640. The Pico's 3.3 V pin feeds the MPU6050 and the ADS1115. Each of those pins is its own 3.3 V source, with the negative end on the return. A separate current source on the 5.2 V wire pays for what that regulator delivers.

The black wires of the NCS2, the Pico, the CANable, and the LavMicro-U plug into the Pi's USB ground. That ground is the same wire as the BEC's negative pin. The red wires of the NCS2, the Pico, and the CANable are cut and landed on the BEC's positive end. The LavMicro-U keeps its red wire in the Pi's USB port, which is that same 5.2 V pin. The green and white data wires stay on the Pi and carry no current here.

## Values used

- Batteries: 2 × 22.2 V nominal in series, 44.4 V
- Fuse: 1 mΩ, a placeholder because Bussmann does not publish its resistance
- Switch: Ron 0.3 mΩ, five HYG015N10NS1TA MOSFETs in parallel at 1.5 mΩ maximum each
- 10 AWG wire: 3.277 mΩ per metre, 0.49 mΩ per 15 cm run
- BEC output: 5.2 V, the factory setting with the 8 V and 12 V jumpers open
- BEC input: 0.36 A. This is 13.9 W divided by Matek's worst efficiency, 88%, and the nominal 44.4 V. Qucs does not compute it from the loads.
- Pi: 1.25 A, the bare-board ceiling
- Pi 3.3 V input: 0.27 A on the 5.2 V wire, the Arducam and the MLX90640 together, including room for the Pi's 3.3 V regulator
- Arducam: 0.3 A from the Pi's 3.3 V pin, its published ceiling
- MLX90640: 0.023 A from that same pin
- LD19: 0.3 A, the startup ceiling
- NCS2: 0.4 A, from Intel's 2 W top at 5 V
- Pico: 0.1 A from the 5.2 V wire, a stand-in. The datasheet gives 9 mA idle and no maximum.
- Pico 3.3 V input: 0.004 A on the 5.2 V wire, named `pico_v1_negative`. This is the MPU6050 and the ADS1115 after the Pico's regulator, on top of the 0.1 A.
- MPU6050: 0.0039 A from the Pico's 3.3 V pin
- ADS1115: 0.00015 A from that same pin
- LavMicro-U: 0.1 A, a stand-in. Saramonic does not publish a current.
- TF-Luna: 0.15 A through 2.67 Ω, a stand-in for a Schottky diode that drops 0.4 V
- CANable: 0.1 A through 4 Ω, both stand-ins. Makerbase publishes neither a current nor a diode drop, and the 4 Ω value is 0.4 V divided by 0.1 A.

## Results at 2.674 A

- BEC positive end: 5.2 V, supplying 2.674 A
- Pi 3.3 V pin: 3.3 V, supplying 0.323 A
- Pico 3.3 V pin: 3.3 V, supplying 0.00405 A
- TF-Luna, after its diode: 4.7995 V. The 0.15 A through 2.67 Ω drops 0.4005 V.
- CANable, after its diode: 4.8 V. The 0.1 A through 4 Ω drops 0.4 V.
- Output current: 1.25 + 0.27 + 0.3 + 0.15 + 0.4 + 0.1 + 0.1 + 0.1 + 0.004 = 2.674 A
- Output power: 5.2 V × 2.674 A = 13.9 W
- Pack current: 0.36 A, so the packs deliver 44.4 V × 0.36 A = 16.0 W
- BEC heat, from the 88% assumption: 16.0 W − 13.9 W = 2.1 W
- TF-Luna diode: 0.06 W
- CANable diode: 0.04 W
- Drop from the packs to the BEC: 0.82 mV. The fuse, the switch, and both 15 cm 10 AWG runs are 2.28 mΩ together.

## Current ceiling

2.674 A is under the BEC's 5 A continuous rating, with 2.3 A to spare. The 9 A peak rating is untouched. The 90 A fuse and the 10 AWG run belong to the actuator rail. This rail draws 0.36 A from the packs, so it does not move that ceiling.

The Pico's 3.3 V pin is rated for 300 mA of external load. The MPU6050 and the ADS1115 draw 4.05 mA of that. The Pi's 3.3 V pin carries the Arducam's 300 mA plus the MLX90640's 23 mA.

Buy two 1 A Schottky diodes, part 1N5817. One is `tfluna_schottky`, striped end toward the TF-Luna. The other is `mks_canable_schottky`, striped end toward the CANable. The TF-Luna's absolute maximum is 5.2 V, so it cannot sit on the BEC output directly. The CANable is rated 3.3 V to 5 V, so 5.2 V is outside its published range. The Pi, the LD19, the NCS2, the Pico, and the LavMicro-U accept 5.2 V and need no diode.

The LavMicro-U's 0.1 A is the only load still taking power through a Pi USB socket. The Pi shares 1.1 A across those sockets. The NCS2, the Pico, and the CANable had their red wires moved so they do not count against that 1.1 A.

## Voltage range

The BEC holds 5.2 V, and both 3.3 V pins hold 3.3 V, across the whole pack range, so the device voltages above do not move. What changes is the current the packs must supply, at 88% efficiency:

- Full charge, 50.4 V: 0.31 A
- Nominal, 44.4 V: 0.36 A
- Nearly empty, 39.6 V: 0.40 A

All three pack voltages are inside the BEC's 9 V to 55 V input range and inside the switch's 12 V to 60 V range.

## Short circuit

This rail sits behind the same JJN-90 as the actuators. The fuse is rated to stop 20 kA at 160 V DC, and it still has to be as close to pack 1 + as possible. A short on the 5.2 V pin is the BEC's own overcurrent protection. Matek rates that protection as self-recovering and tolerant of an output short for 2 seconds. The 90 A fuse will not open for a 5 V-side short, because the BEC's input current stays near 0.4 A.

## Limits of the simulation

Qucs holds the BEC at 5.2 V, both 3.3 V pins at 3.3 V, and the packs at a fixed voltage. The 0.36 A input is typed in by hand. Adding a load does not raise it. The run does not show the BEC's 30 mV of ripple, a hot diode's changing drop, the fuse blowing, or a sag when the actuators pull hard. At 90 A the actuator rail only fell by 0.2 V, which still leaves the BEC far above its 9 V minimum.

The Pico and the LavMicro-U are 0.1 A stand-ins. The CANable's 0.1 A is a stand-in too. The NCS2's 0.4 A is its published top, not a measured running current. The 2.67 Ω and 4 Ω resistors stand in for the two 1N5817 diodes. 10 AWG is the battery-side run only. The short 5 V and 3.3 V branch wires are not drawn yet. The antispark switch does not fully isolate the batteries when it is off. Unplug the XT90 for storage, and disconnect the switch while charging.

## Stairs

The stair camera is the RealSense Depth Module D430 plus a Vision Processor D4 board, Amazon B0BSC5RVWT. The D4 board computes the depth. The closest depth is about 0.1 m at 424×240 and about 0.28 m at 1280×720. The data plug is J2, the lower USB 3.0 socket, and the LavMicro-U comes off the dog so that socket is free. The red wire is cut and lands on the BEC at up to 0.7 A. The BEC's 5.2 V output is inside the camera's 4.75 V to 5.25 V window, so there is no diode. Black and the SuperSpeed pairs stay in the plug. This run still has the LavMicro-U at 0.1 A and does not have the camera. The next run drops that 0.1 A, adds 0.7 A, and raises `mateksys_bec_input` by hand from 0.36 A to 0.44 A. The 5.2 V side becomes 3.274 A, and 5.2 V × 3.274 A is 17.0 W. The BEC's 5 A rating still has room. The camera's return is the Pi USB ground, and its 0.7 A does not come from the Pi's 1.1 A USB budget.

## TODO

- Add the RealSense D430 to this rail and remove the LavMicro-U, then run it again. The camera is chosen. Its red wire is on the BEC at up to 0.7 A, and `mateksys_bec_input` becomes 0.44 A.
- Calculate the wire lengths and adjust the wires within the simulation to reflect real resistance values
- Add the pack 1 + to fuse lead, the series link between the two packs, and the 5 V and 3.3 V branch wires as resistors
- Replace the fuse placeholder resistance if Bussmann's datasheet or a measurement gives a real value
- Replace the Pico and CANable stand-in currents if a measured or published maximum turns up
- Replace the two diode resistors with the 1N5817's measured forward drop at 0.15 A and 0.1 A
- Raise `mateksys_bec_input` by hand whenever a load is added. At 88% it is output power divided by pack voltage.
- In the combined simulation, check the BEC input while the actuators pull 90 A, and add a capacitor only if that input falls toward 9 V

## Previous run

```
Starting new simulation on Sat 05. Dec 2026 at 11:24:57:717

creating netlist... done.
Starting /Applications/qucs-s.app/Contents/MacOS/bin/qucsator_rf

project location: 
modules to load: 0
factorycreate.size() is 0
factorycreate has registered:
parsing netlist...
checking netlist...
line 7: checker warning, extraneous property `Type' is invalid in `Switch:flipsky_antispark_pro_v3'
subcircuit root
  Vdc:o_130c_5000_6s1p_xt90_0 _net0 _net1 U="22.2V"
  Vdc:o_130c_5000_6s1p_xt90_1 _net1 gnd U="22.2V"
  R:bussmann_jjn_90 _net0 _net2 R="0.001" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
  Switch:flipsky_antispark_pro_v3 _net2 _net3 init="on" time="0.001s" Ron="0.0003" Roff="1e+12" Temp="26.85" MaxDuration="1e-06" Transition="spline" Type="SPST"
  R:wire_10awg_1 _net3 _net4 R="0.00049" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
  R:wire_10awg_0 _net5 gnd R="0.00049" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
  Vdc:mateksys_bec_12s_pro _net6 _net5 U="5.2V"
  Idc:raspberrypi_4b _net5 _net6 I="1.25A"
  Idc:ld19 _net5 _net6 I="0.3A"
  Idc:tfluna _net5 _net7 I="0.15A"
  R:tfluna_schottky _net6 _net7 R="2.67" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
  Idc:movidius_ncs2 _net5 _net6 I="0.4A"
  Idc:mks_canable_v2_pro _net5 _net8 I="0.1A"
  R:mks_canable_schottky _net6 _net8 R="4" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
  Idc:saramonic_lavmicro_u _net5 _net6 I="0.1A"
  Idc:b003503 _net5 _net9 I="0.3A"
  Vdc:raspberrypi_3v3_positive _net9 _net5 U="3.3V"
  DC:intelligence_power_rail Temp="26.85" reltol="0.001" abstol="1e-12A" vntol="1e-06V" saveOPs="no" MaxIter="150" saveAll="no" convHelper="none" Solver="CroutLU"
  Vdc:pico_3v3_positive _net10 _net5 U="3.3V"
  Idc:mlx90640 _net5 _net9 I="0.023A"
  Idc:mpu6050 _net5 _net10 I="0.0039A"
  Idc:ads1115 _net5 _net10 I="0.00015A"
  Idc:pico_v1 _net5 _net6 I="0.1A"
  Idc:pico_v1_negative _net5 _net6 I="0.004A"
  Idc:mateksys_bec_input _net5 _net4 I="0.36A"
  Idc:raspberrpypi_3v3_negative _net5 _net6 I="0.27A"
netlist content
     14 Idc instances
      1 Switch instances
      1 DC instances
      5 R instances
      5 Vdc instances
creating netlist...
NOTIFY: intelligence_power_rail: creating node list for DC analysis
NOTIFY: intelligence_power_rail: solving DC netlist

Simulation ended on Sat 05. Dec 2026 at 11:24:57:822
Ready.
```
