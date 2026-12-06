## method

A model in this folder is accepted or rejected in a fixed order. The dog has to walk. A design that walks can then be ranked by the stairs. Every design is held to the actuator current and to the weight that design actually has. Leg length, cross-section, material, and the gait are still open. The parts in `electrical/components/` are already chosen.

### requirement

The dog must walk reliably. A check of that needs a surface, a speed, a distance, and the event that counts as a failure. Those four are not stated. Until they are, a model stays incomplete on this requirement.

### objective

The preferred climb is a flight of wooden stairs. Each tread is 11 in deep (279.4 mm) and each riser is 8 in high (203.2 mm). The number of steps is not stated. The friction of the foot on that wood is not stated, and a stair check uses a measured value for it. The climb is applied to a design that already walks.

### current

Each EduLite05 is budgeted at 7.4 A of battery current. Twelve actuators at that budget are 88.8 A. The JJN-90 is rated 90 A, which leaves 1.2 A on the fuse. The intelligence rail shares that fuse. Its pack current in `electrical/spice/artemis_electrical_system/` is 0.44 A at the nominal 44.4 V and about 0.49 A on a nearly empty pack, so the 1.2 A covers that rail and leaves margin. The rail study itself still places each actuator at 7.5 A, which fills the 90 A rating before the rail is added. This folder uses 7.4 A.

The shaft limits are unchanged. Peak torque is 6 N·m, the rated point is 1.8 N·m at 100 rpm, and the phase peak is 11 A. At the actuator-rail voltages, 7.4 A is about 292 W on an empty pack (39.4 V), about 327 W at the nominal working voltage (44.2 V), and about 371 W on a full pack (50.2 V). A current check uses the empty-pack figure, because the same 7.4 A produces the least electrical power there. Shaft power is torque times shaft speed. At 100 rpm, 6 N·m is 63 W. Actuator efficiency is not stated. Shaft power above the empty-pack electrical power fails at any efficiency. Shaft power below it waits on a measured efficiency. The twelve battery currents are summed at each instant of the gait, and the fuse sees that sum plus the intelligence rail.

### weight

The fixed weight is at least the sum of every device on the dog whose specification states a weight. That account is in `mechanical/README.md`. The sum is 4510 g. The actuator tolerance of ±3 g and the pack tolerance of ±2 g move it by ±40 g, so a check starts from 4550 g. The antispark switch, the MPU6050, the four FSR402 sensors, the wire, the LD19 cable, the D430 flat cable, the printed parts, and the fasteners sit outside that sum. Each one raises the weight when it is known.

No target weight is set. The weight the legs can carry depends on leg length and on how many feet are down, and both of those come from the model. Each design is checked at its own weight: the 4550 g floor, plus the unweighed parts once known, plus the printed structure in the model. Structure may be added while hip torque stays at or under 6 N·m and each actuator stays at or under 7.4 A. The weight at which either limit is reached is the ceiling for that geometry, and it is written down with the geometry.

### check

A walk is a path of the body and the feet. The joint angles are the angles that put the feet on that path. Static hip torque is that foot's share of the design's weight, times the horizontal distance from the hip to the foot. Torque above 6 N·m fails the pose. Joint speed follows from the foot velocity along the path. Shaft power is that torque times that speed. It is compared with the electrical power of 7.4 A at the bus voltage of that pose, and 292 W is the tight case. The twelve currents in that instant are summed with the intelligence rail and compared with 90 A.

The same check is then run on the stair. The foot path has to clear an 8 in riser and land one tread depth, 11 in, onto the next wooden tread. A design that completes the flight and still walks is preferred. The foot force available in either check is 6 N·m divided by the leg length of that design.

## research

The dogs are in `robot_dogs/`: `artemis/`, `spot/`, `anymal-2016/`, `anymal-b/`, `anymal-c/`, `anymal-d/`, `go-2/`, `cheetah-3/`, and `cheetah-mini/`. Each folder carries `specifications.md`. A missing figure is written as "not stated." Hip distances are the front-to-back and side-to-side spans of the abduction hips. The flexion hips sit farther out by the abduction link. Joint figures are torques.
