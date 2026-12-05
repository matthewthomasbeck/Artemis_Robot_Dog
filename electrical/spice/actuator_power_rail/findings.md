# Findings

## Circuit

Pack 1 + → Bussmann JJN-90 fuse → Flipsky Antispark Switch Pro V3 → 10 AWG wire → 12 EduLite05 in parallel → 10 AWG wire → pack 2 −

## Values used

- Batteries: 2 × 22.2 V nominal in series, 44.4 V
- Fuse: 1 mΩ, a placeholder because Bussmann does not publish its resistance
- Switch: Ron 0.3 mΩ, five HYG015N10NS1TA MOSFETs in parallel at 1.5 mΩ maximum each
- 10 AWG wire: 3.277 mΩ per metre, 0.49 mΩ per 15 cm run
- Actuators: 7.5 A each, 90 A total, the most the fuse lets through

## Results at 90 A

- Actuator rail: 44.24 V on the positive side, 0.04 V on the return, 44.2 V across the actuators
- Total drop: 0.2 V
- Fuse: 0.09 V, 8.1 W, overstated by the placeholder resistance
- Each 15 cm wire: 0.04 V, 4.0 W
- Switch: 0.03 V, 2.4 W
- Total heat: 18 W

## Current ceiling

The 90 A fuse is the ceiling for the whole rail. 12 actuators at their 11 A maximum would draw 132 A and blow it, so the robot stops instead of overheating the switch or wire. The switch is rated 100 A continuous, so the 90 A fuse protects it with 10% margin. The actuator current limits could be set to 7.5 A each so the fuse does not blow when all 12 work hard at once.

## Voltage range

- Full charge: 2 × 25.2 V = 50.4 V, about 50.2 V at the actuators
- Nearly empty: 2 × 19.8 V = 39.6 V, about 39.4 V at the actuators

Both are inside the switch's 12 V to 60 V range and the EduLite05's 12 V undervoltage and 60 V overvoltage faults.

## Short circuit

A dead short across two 650 A packs could exceed several thousand amps. The Blue Sea MRBF fuse could only safely stop 2000 A at 58 V DC, so the JJN-90 was chosen instead. It is rated to stop 20 kA at 160 V DC. A short between a pack and the fuse is not protected, so the fuse goes as close to pack 1 + as possible.

## Limits of the simulation

Qucs does not model temperature, the fuse blowing, or the actuators' current changing over time. Wire gauge comes from the heat per metre above, not from the simulation. 10 AWG is only acceptable because it is fine-strand silicone wire, rated to 200 °C, in short runs. Long or bundled runs need to be checked again. The antispark switch does not fully isolate the batteries when it is off. Unplug the XT90 for storage, and disconnect the switch while charging.

## TODO

- Calculate the wire lengths and adjust the wires within the simulation to reflect real resistance values
- Add the pack 1 + to fuse lead and the series link between the two packs as resistors
- Replace the fuse placeholder resistance if Bussmann's datasheet or a measurement gives a real value

## Previous run

```
Starting new simulation on Fri 04. Dec 2026 at 19:13:35:115

creating netlist... done.
Starting /Applications/qucs-s.app/Contents/MacOS/bin/qucsator_rf

project location:
modules to load: 0
factorycreate.size() is 0
factorycreate has registered:
parsing netlist...
checking netlist...
line 20: checker warning, extraneous property `Type' is invalid in `Switch:flipsky_antispark_pro_v3'
subcircuit root
  Vdc:o_130c_5000_6s1p_xt90_0 _net0 _net1 U="22.2V"
  Vdc:o_130c_5000_6s1p_xt90_1 _net1 gnd U="22.2V"
  DC:actuator_power_rail Temp="26.85" reltol="0.001" abstol="1e-12A" vntol="1e-06V" saveOPs="no" MaxIter="150" saveAll="no" convHelper="none" Solver="CroutLU"
  R:bussmann_jjn_90 _net0 _net2 R="0.001" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
  Idc:edulite05_11 _net3 _net4 I="7.5A"
  Idc:edulite05_0 _net3 _net4 I="7.5A"
  Idc:edulite05_1 _net3 _net4 I="7.5A"
  Idc:edulite05_2 _net3 _net4 I="7.5A"
  Idc:edulite05_3 _net3 _net4 I="7.5A"
  Idc:edulite05_4 _net3 _net4 I="7.5A"
  Idc:edulite05_5 _net3 _net4 I="7.5A"
  Idc:edulite05_6 _net3 _net4 I="7.5A"
  Idc:edulite05_7 _net3 _net4 I="7.5A"
  Idc:edulite05_8 _net3 _net4 I="7.5A"
  Idc:edulite05_9 _net3 _net4 I="7.5A"
  Idc:edulite05_10 _net3 _net4 I="7.5A"
  Switch:flipsky_antispark_pro_v3 _net2 _net5 init="on" time="0.001s" Ron="0.0003" Roff="1e+12" Temp="26.85" MaxDuration="1e-06" Transition="spline" Type="SPST"
  R:wire_10awg_1 _net5 _net4 R="0.00049" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
  R:wire_10awg_0 _net3 gnd R="0.00049" Temp="26.85" Tc1="0" Tc2="0" Tnom="26.85"
netlist content
     12 Idc instances
      1 Switch instances
      1 DC instances
      3 R instances
      2 Vdc instances
creating netlist...
NOTIFY: actuator_power_rail: creating node list for DC analysis
NOTIFY: actuator_power_rail: solving DC netlist

Simulation ended on Fri 04. Dec 2026 at 19:13:35:189
Ready.
```
