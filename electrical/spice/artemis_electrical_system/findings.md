# Findings

## Circuit

Pack 1 + → Bussmann JJN-90 fuse → Flipsky Antispark Switch Pro V3 → 10 AWG wire → the twelve EduLite05 in parallel and the Matek BEC12S-PRO IN on that same node. The BEC holds OUT at 5.2 V and feeds the intelligence loads: the Pi, the LD19, the NCS2, the Pico, and the LavMicro-U directly, and the TF-Luna and the CANable through a series diode. The Pi's 3.3 V pin feeds the Arducam and the MLX90640. The Pico's 3.3 V pin feeds the MPU6050 and the ADS1115. One 10 AWG return goes back to pack 2 −, so the fuse, the switch, and both wire runs carry the actuator current and the BEC's input current together.

## Values used

- Batteries: 2 × 22.2 V nominal in series, 44.4 V
- Fuse: 1 mΩ, a placeholder because Bussmann does not publish its resistance
- Switch: Ron 0.3 mΩ, five HYG015N10NS1TA MOSFETs in parallel at 1.5 mΩ maximum each
- 10 AWG wire: 3.277 mΩ per metre, 0.49 mΩ per 15 cm run
- Actuators: 7.5 A each, 90 A total
- BEC output: 5.2 V, the factory setting with the 8 V and 12 V jumpers open
- BEC input: 0.36 A, carried over from the intelligence rail. This is 13.9 W divided by Matek's worst efficiency, 88%, and the nominal 44.4 V.
- Intelligence loads: the same currents as `intelligence_power_rail/`. The 5.2 V side is 2.674 A.

## Results at 90.36 A

- Actuator rail: 44.24 V on the positive side, 0.04 V on the return, 44.19 V across the actuators
- BEC input: 44.19 V
- BEC positive end, measured from the return: 5.2 V, supplying 2.674 A
- Pi 3.3 V pin: 3.3 V, supplying 0.323 A
- Pico 3.3 V pin: 3.3 V, supplying 0.00405 A
- TF-Luna, after its diode: 4.7995 V
- CANable, after its diode: 4.8 V
- Total drop from the packs to the actuators: 0.21 V
- Fuse: 0.09 V, 8.2 W, overstated by the placeholder resistance
- Switch: 0.03 V, 2.4 W
- Each 15 cm wire: 0.04 V, 4.0 W
- Heat in the fuse, the switch, and the two wires: 18.6 W
- Pack current: 90.36 A, which is 90 A of actuators plus the 0.36 A BEC input

The return wire lifts every absolute node by 0.04 V. The device voltages above are measured from that return, and they match the intelligence rail.

## Current ceiling

The 90 A fuse is still the ceiling. This run puts 90.36 A through it because the BEC's pack current shares the fuse with the twelve actuators at 7.5 A. The JJN-90's 90 A figure is the current it is meant to carry. A listed fuse is tested at 110% of that rating without opening, and 110% of 90 A is 99 A, so 90.36 A does not open it. Twelve actuators at their real 11 A ceiling would be 132 A, and that does open it. The switch is rated 100 A continuous. The 10 AWG heat stays at 4.0 W per 15 cm, the same figure as the actuator rail. The BEC still supplies 2.674 A of its 5 A continuous rating.

No capacitor was added. At 90 A the BEC input is 44.19 V, which is far above the BEC's 9 V minimum.

## Voltage range

The current sources do not change with pack voltage, so the 0.21 V drop stays put and the BEC holds 5.2 V:

- Full charge, 50.4 V at the packs: about 50.2 V across the actuators, and about 50.2 V at the BEC input
- Nearly empty, 39.6 V at the packs: about 39.4 V across the actuators, and about 39.4 V at the BEC input

Both ends are inside the switch's 12 V to 60 V range, the EduLite05's 12 V and 60 V faults, and the BEC's 9 V to 55 V input range. The typed 0.36 A is the nominal-pack figure. On a full pack it would be about 0.31 A, and on a nearly empty pack about 0.40 A.

## Short circuit

A dead short across the two packs could exceed several thousand amps. The JJN-90 is rated to stop 20 kA at 160 V DC. A short between a pack and the fuse is not protected, so the fuse goes as close to pack 1 + as possible. A short on the 5.2 V pin is the BEC's own overcurrent protection, which Matek rates as self-recovering and tolerant of an output short for 2 seconds. The 90 A fuse will not open for a 5 V-side short.

## Limits of the simulation

Qucs holds the BEC at 5.2 V, both 3.3 V pins at 3.3 V, and the packs at a fixed voltage. The 0.36 A input is typed in by hand. The run does not show the BEC's 30 mV of ripple, a hot diode's changing drop, the fuse blowing, or a sag while the actuators start. The steady 90 A case is the only actuator load this run contains.

The Pico and the LavMicro-U are 0.1 A stand-ins. The CANable's 0.1 A is a stand-in too. The two diode resistors stand in for the 1N5817s. The two 10 AWG runs are 15 cm each. The pack-to-fuse lead, the series link, and the branch wires to each device are not drawn yet. Signal wires are not in this diagram. The antispark switch does not fully isolate the batteries when it is off. Unplug the XT90 for storage, and disconnect the switch while charging.

## Wiring

The 5.2 V positives come from the BEC's output pin. The grounds of the sensors and the USB devices land on the Pi or the Pico, and those two boards carry that ground back to the BEC negative. One ground path. A second ground from the same device to the battery makes a loop.

- Pi: 5 V and ground both land on the BEC. Header pin 2 is 5 V and header pin 6 is ground. This ground is the one the USB sockets use.
- D430: cut the red wire and land it on the BEC positive. Leave black and the SuperSpeed pairs in the Pi USB plug on J2. There is no diode. The LavMicro-U is off the dog. This run still feeds that microphone at 0.1 A.
- NCS2 and Pico: cut the red wire and land it on the BEC positive. Leave black, green, and white in the Pi USB plug. The Pico's red wire is pin 40, VBUS.
- CANable: cut the red wire, run it through a 1N5817 with the stripe toward the CANable, and land the other end of the diode on the BEC positive. Leave black, green, and white in the Pi USB plug.
- LD19: P5V to the BEC positive, with no diode. GND and PWM to Pico pin 3. Tx to Pico GP1, pin 2.
- TF-Luna: +5V through a 1N5817, stripe toward the TF-Luna, other end on the BEC positive. GND to Pico pin 13. TXD to Pico GP9, pin 12. RXD left open. The mode pin left open, so the sensor stays on UART.
- Arducam: the ribbon. Power is the Pi's 3.3 V pin, ground is a Pi GND pin.
- MLX90640: VDD on Pi header pin 1, GND on header pin 9, SDA on header pin 3, SCL on header pin 5. Header pins 3 and 5 already pull the bus up. Pico GP14, GP15, and pin 18 are not used.
- MPU6050 and ADS1115: VDD on Pico pin 36, GND on Pico pin 38, SDA on GP4, SCL on GP5. Each ADS1115 input has one FSR402 from pin 36 and a 10 kΩ to pin 38.
- USB sockets, header up and the ports facing you: J1 upper USB 3.0 is the NCS2, J2 lower USB 3.0 is the D430, J3 upper USB 2.0 is the Pico, J4 lower USB 2.0 is the CANable. Revision A of the sheet still shows the LavMicro-U in J2.

The TF-Luna's +5V pin and its TXD pin are different wires. TXD is a 3.3 V UART output, including while the sensor is powered from the BEC. Idle, that wire sits at about 3.3 V, which is what Pico GP9 is built to receive. The 5.2 V rail does not travel down TXD. The LD19 Tx pin is the same kind of 3.3 V output into GP1. A Pico GPIO is not 5 V tolerant, so the 5 V wire has to stay on the power pin. Landing +5V on GP9 would destroy that pin. The signal wire does not do that. The USB green and white wires are data, not 5 V, and they stay in the Pi plug.

The trunk that carries about 90 A is the 10 AWG 200°C silicone copper. Red is VBAT+. Black is the return, and black is also the series link from pack 1 − to pack 2 +. Each actuator branch, the BEC input, and the BEC ground on the battery side are 14 AWG 200°C silicone copper, red on the positive and black on the return. The 5.2 V return in this run is 2.674 A and leaves on four jumpers, Pi pins 6, 14, 20, and 25. With the LavMicro-U removed and the D430 added it is 3.274 A. Pin 9 stays the MLX90640 ground. The 5.2 V branches, the 3.3 V branches, and the lidar grounds are the XINGYHENG 24 AWG tinned-copper jumpers, ASIN B07S62XN5M, rated 2 A and 25 V, each 200 mm. Jumper red is 5.2 V, blue is 3.3 V, and black is a lidar ground. CAN_H and SCL are jumper yellow. CAN_L and SDA are jumper white. The jumpers stay off the battery trunk. Silicone lengths are not measured. A signal wire never shares a conductor with a power pin.

## Stairs

The stair camera is the RealSense Depth Module D430 plus a Vision Processor D4 board, Amazon B0BSC5RVWT. The D4 board computes the depth. The closest depth is about 0.1 m at 424×240 and about 0.28 m at 1280×720. The data plug is J2, the lower USB 3.0 socket, and the LavMicro-U comes off the dog so that socket is free. The red wire is cut and lands on the BEC at up to 0.7 A. The BEC's 5.2 V output is inside the camera's 4.75 V to 5.25 V window, so there is no diode. Black and the SuperSpeed pairs stay in the plug. This run still has the LavMicro-U at 0.1 A and does not have the camera. The next run drops that 0.1 A, adds 0.7 A, and raises `mateksys_bec_input` by hand from 0.36 A to 0.44 A. The 5.2 V side becomes 3.274 A, and 5.2 V × 3.274 A is 17.0 W. The BEC's 5 A rating still has room. The camera's return is the Pi USB ground, and its 0.7 A does not come from the Pi's 1.1 A USB budget.

## TODO

- Add the RealSense D430 to this diagram and remove the LavMicro-U, then run it again. The camera is chosen. Its red wire is on the BEC at up to 0.7 A, and `mateksys_bec_input` becomes 0.44 A.
- Measure every run and put its length into the simulation as a resistance. The gauges are the wires in `components/wire`. The 15 cm trunk in this run is still a stand-in.
- Add the pack 1 + to fuse lead, the series link between the two packs, and those branch wires as resistors
- Buy two 1N5817 diodes. One is `tfluna_schottky`, stripe toward the TF-Luna. The other is `mks_canable_schottky`, stripe toward the CANable.
- Replace the fuse placeholder resistance if Bussmann's datasheet or a measurement gives a real value
- Replace the Pico and CANable stand-in currents if a measured or published maximum turns up
- Replace the two diode resistors with the 1N5817's measured forward drop at 0.15 A and 0.1 A
- Add the Pi peripherals, the Pico peripherals, and the actuator CAN wiring when those signals are ready. This power run does not include them.
- Add a capacitor only if a later run shows the BEC input falling toward 9 V. This run does not.

## Previous run

```
Starting new simulation on Sat 05. Dec 2026 at 12:22:50:755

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
  Vdc:pico_3v3_positive _net10 _net5 U="3.3V"
  Idc:mlx90640 _net5 _net9 I="0.023A"
  Idc:mpu6050 _net5 _net10 I="0.0039A"
  Idc:ads1115 _net5 _net10 I="0.00015A"
  Idc:pico_v1 _net5 _net6 I="0.1A"
  Idc:pico_v1_negative _net5 _net6 I="0.004A"
  Idc:mateksys_bec_input _net5 _net4 I="0.36A"
  Idc:raspberrpypi_3v3_negative _net5 _net6 I="0.27A"
  DC:artemis_electrical_system Temp="26.85" reltol="0.001" abstol="1e-12A" vntol="1e-06V" saveOPs="no" MaxIter="150" saveAll="no" convHelper="none" Solver="CroutLU"
  Idc:edulite05_1 _net5 _net4 I="7.5A"
  Idc:edulite05_2 _net5 _net4 I="7.5A"
  Idc:edulite05_3 _net5 _net4 I="7.5A"
  Idc:edulite05_4 _net5 _net4 I="7.5A"
  Idc:edulite05_5 _net5 _net4 I="7.5A"
  Idc:edulite05_6 _net5 _net4 I="7.5A"
  Idc:edulite05_7 _net5 _net4 I="7.5A"
  Idc:edulite05_8 _net5 _net4 I="7.5A"
  Idc:edulite05_9 _net5 _net4 I="7.5A"
  Idc:edulite05_10 _net5 _net4 I="7.5A"
  Idc:edulite05_11 _net5 _net4 I="7.5A"
  Idc:edulite05_12 _net5 _net4 I="7.5A"
netlist content
     26 Idc instances
      1 Switch instances
      1 DC instances
      5 R instances
      5 Vdc instances
creating netlist...
NOTIFY: artemis_electrical_system: creating node list for DC analysis
NOTIFY: artemis_electrical_system: solving DC netlist

Simulation ended on Sat 05. Dec 2026 at 12:22:50:836
Ready.
```
