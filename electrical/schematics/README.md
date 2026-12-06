## setup

This folder is edited in QElectroTech on the Intel Mac and on Ubuntu. Each official diagram is a `.qet` project, and the written sheet is exported from that project. The devices on a sheet are the ones named in `components/`.

## artemis.qet

`artemis.qet` is revision A. Sheet 1 is the notes and the limits from the combined spice run. Sheet 2 is the two packs, the JJN-90, and the antispark switch. Sheet 3 is the twelve EduLite05 and the CAN bus. Sheet 4 is the Matek BEC. Sheet 5 is the Pi, the USB devices, the Arducam, and the MLX90640. Sheet 6 is the Pico, the two lidars, the MPU-6050, the ADS1115, and four FSR402 sensors.

The stair camera is the RealSense Depth Module D430 plus a Vision Processor D4 board. Revision A does not show it, and that revision still shows the LavMicro-U. The Coral accelerator is not on it. The NCS2 is the inference device.

An arrow carrying a name is that same conductor on the other sheet. VBAT+ is the positive after the switch. GND is the one return, including the 10 AWG back to pack 2 −.

## wires

`=` is 10 AWG silicone copper. `-` is 14 AWG silicone copper. `~` is the hobby PVC pinout wire. Lengths are not measured. `<split>` is where one trunk becomes the branches.

Battery positive and the return. The switch MOSFETs open the positive. The negative passes through the switch. The BEC here is its battery input, on the same node as the actuators.

```
[pack 1 +]={10 red}=[fuse]={10 red}=[switch +]={10 red}=<split>-{13 × 14 red}-[12 actuators +, BEC IN]

[pack 1 −]={10 black}=[pack 2 +]
[pack 2 −]={10 black}=[switch −]={10 black}=<split>-{13 × 14 black}-[12 actuators −, BEC GND]
```

5.2 V starts at the BEC output. Those runs are the 24 AWG jumpers. The listing rates one jumper at 2 A. In the combined run the Pi wire carries 1.62 A and the other jumpers carry 0.4 A or less. Without the microphone the Pi wire carries 1.52 A, and the D430 jumper carries up to 0.7 A. The stripe is the diode end toward the device. The NCS2, the D430, the Pico, and the CANable keep their USB plugs in the Pi, and the jumper replaces the red conductor that was cut out of each cable. Black, USB green, and USB white stay in the plug. The NCS2 and the D430 also keep their SuperSpeed pairs. The D430 is not drawn on revision A.

```
[BEC OUT]~{red}~<split>
        ~{red}~[Pi pin 2]
        ~{red}~[LD19 P5V]
        ~{red}~[NCS2 VBUS]
        ~{red}~[D430 VBUS]
        ~{red}~[Pico pin 40]
        ~{red}~[D1, stripe toward the TF-Luna]~{red}~[TF-Luna +5V]
        ~{red}~[D2, stripe toward the CANable]~{red}~[CANable VBUS]
```

Sockets, with the header up and the ports facing you: J1 upper USB 3.0 is the NCS2, J2 lower USB 3.0 is the D430, J3 upper USB 2.0 is the Pico, J4 lower USB 2.0 is the CANable. The D430 red wire is cut and lands on the BEC. Black and the SuperSpeed pairs stay in J2. The LavMicro-U is off the dog. Revision A of the sheet still has that microphone's whole plug, red included, in J2.

The 5.2 V return in the combined run is 2.674 A. With the LavMicro-U removed and the D430 added it is 3.274 A. It leaves the Pi on four ground pins, each on its own jumper. Pin 9 stays the MLX90640 ground. The lidar grounds are under 2 A. The D430 return uses the Pi USB ground.

```
[BEC GND]~{black}~[Pi pin 6]
[BEC GND]~{black}~[Pi pin 14]
[BEC GND]~{black}~[Pi pin 20]
[BEC GND]~{black}~[Pi pin 25]
[LD19 GND]~{black}~[Pico pin 3]
[TF-Luna GND]~{black}~[Pico pin 13]
```

Pi pin 6 is the same ground as the battery return. The USB blacks use it through the Pi. LD19 PWM is tied to LD19 GND at the sensor. LD19 Tx and TF-Luna TXD stay in the lidar cables and land on Pico GP1 and GP9.

CAN is one hobby pair through the actuators in order, then the CANable. Actuator power stays on the red and black 14 AWG. CANable power stays on the red jumper through D2.

```
[M1 CAN_H]~{yellow}~[M2 CAN_H]~{yellow}~ … ~{yellow}~[M12 CAN_H]~{yellow}~[CANable CAN_H]
[M1 CAN_L]~{white}~[M2 CAN_L]~{white}~ … ~{white}~[M12 CAN_L]~{white}~[CANable CAN_L]
```

The CANable jumper is the 120 Ω terminator at its end. The other 120 Ω is across the pair at M1, and only if that actuator does not already terminate. The CANable CAN ground pin stays on the adapter. Both ends already share the BEC ground.

Jumper red is 5.2 V. Jumper blue is 3.3 V. Green inside a USB cable is data. Jumper white is CAN_L. White inside a USB cable stays in the plug. Each jumper is 200 mm.
