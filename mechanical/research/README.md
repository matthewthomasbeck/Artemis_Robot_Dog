## method

A model in this folder is accepted or rejected in a fixed order. The dog has to trot. A design that trots can then be ranked by the stairs, and a trot that does not climb is still accepted. Every design is held to the actuator current and to the 6.5 kg weight budget. The calf is 23 mm thick. The thigh and the calf are equal, and three lengths are drawn: 176.8 mm, 279.9 mm, and 586.9 mm. Thigh cross-section and material are still open. The gait is a trot with two feet down. Front-to-back hip spacing is 345 mm, and the body lies on the stair slope. Clearance on a riser is 30 mm. Straightening left in the stance is 60 mm. The parts in `electrical/components/` are already chosen.

explained simply: The motors, the battery, and the fuse are already bought. The calf bone is 23 mm thick. The dog is budgeted at 6.5 kg, and the paw clears a step by 30 mm. Each stance keeps 60 mm of straightening. Three stick lengths are drawn: a short one at 176.8 mm, a middle one at 279.9 mm, and a long one at 586.9 mm. The step pattern is a trot: two paws down. First the dog has to trot. Stairs come after that, and a dog that trots without climbing still passes. Every design is judged with the motors it really has and that weight budget.

### requirement

The dog must trot reliably on the hard wood floor. A check of that needs a surface, a speed, a distance, and the event that counts as a failure. The surface is that hard wood. The failure events that do not wait are a fall and the pose limits in the check: 6 N·m at the hip and at the knee, 7.4 A at each actuator, and 90 A at the fuse. Speed and distance are the values a learned policy holds on that floor. Until a policy is run, a model stays incomplete on those two.

explained simply: The floor is the same hard wood as the stairs. Falling, or asking a motor for more than it can give, is already a failure. How fast and how far are what the learned trot shows when it runs. Those two get written down from that run, and the next policy is judged on the same line.

### objective

The preferred climb is a flight of wooden stairs. Each tread is 11 in deep (279.4 mm) and each riser is 8 in high (203.2 mm). The flight has no fixed count. Walking up stairs is that step repeated, for as many steps as the flight has. The foot is TPU on the hard wood of these stairs. Slip started when that wood was the hypotenuse of a right triangle, 20 in along the wood and 11 in of rise. The slip angle is arcsin(11 / 20), 33.4°. The grip number is the tangent of that angle, 11 / √(20² − 11²), 0.659. A foot slips when the force along the wood is greater than 0.659 times the force into the wood. The stair line is 36°, and each tread is flat, so the foot stands on level wood. The 33.4° number is the steepest ramp of this wood that holds the foot. The climb is applied to a design that already trots, and it is dropped when keeping it would give up the trot.

explained simply: The stair is 11 inches deep and 8 inches tall, about 36 degrees from one step to the next, and one step along the slope is about 345 mm. There is no special number of steps. The same step repeats. You tipped the stair wood until a TPU foot slid. The board was 20 inches long and the high end was 11 inches up, which is a 33 degree ramp. The stickiness number is 0.659. The paw can push along the wood about two thirds as hard as it pushes into the wood, and then it slides. The steps themselves are flat. The foot is not standing on a 36 degree ramp. A ramp of this wood steeper than 33 degrees lets the foot slide. A flat step holds the foot until the shove along the step gets too big. If climbing means the dog can no longer trot on two paws, the climb is given up and the trot stays.

### geometry

The stair fixes the step. The reach fixes the short links. The plant at 6.5 kg fixes the long links.

Front-to-back hip spacing is locked at the distance from one foothold to the next along the stair, the square root of (riser² + tread²), 345 mm. The body is locked on the slope arctan(riser / tread), 36°.

Clearance is 30 mm. Required shortening is the riser plus clearance, 233.2 mm. Extension reserve is 60 mm, so a stance keeps that much straightening unused and the leg is not locked straight.

The calf is 23 mm thick. The hip motor is a circle of 46.3 mm about the hip axis. The distance from the hip axis to the calf centerline is link length × sin(fold stop). The surfaces meet when that distance equals 34.7 mm, the hip radius plus the calf radius. The fold stop keeps 5 mm of air, so that distance is 39.7 mm. Folded, the hip-to-foot distance is about 40 mm.

Foot force is 6.5 kg × 9.81 / 2, which is 31.9 N. The gait is a trot, so two feet are down and one foot holds half the weight. Knee moment is that force times the knee offset. The motor holds 1.8 N·m while it works. The 6 N·m peak is a short burst. Belt ratio is the stance moment divided by 1.8. A result below 1 means no extra belt. With 60 mm of straightening, every length that can reach the next tread stands past 1.8 N·m. The peak covers that stance. The rated hold does not.

The short pair is the shortest that reaches the next tread with the hip held still. The foot starts under the hip. The next foothold is 279.4 mm forward and 203.2 mm up. The hip-to-foot distance, 60 mm short of a straight leg, equals the distance from the hip to that foothold. Each link is 176.8 mm. The hip is 293.7 mm over the foot. Each link is 33.9° off vertical. The angle between the links is 112.3°. The knee offset is 98.5 mm, and the stance moment is 3.14 N·m. The fold stop is 13.0°, so this stance can still shorten 254 mm. That is more than the 233.2 mm the riser and the clearance ask for. Setting the foot on that next tread, with the knee on the upper side of the hip-to-foot line, asks for 3.49 N·m. The peak covers that plant.

The medium pair is the length where the calf hangs straight down onto the next tread. The thigh runs from the hip to a knee that sits over that foothold, and the two links are equal. The plant does not twist the knee. Each link is 279.9 mm. The hip is 499.8 mm over the foot. Each link is 26.8° off vertical, with 60 mm of straightening left. The angle between the links is 126.5°. The knee offset in the stance is 126.1 mm, and the stance moment is 4.02 N·m. The fold stop is 8.1°. This is the reasonable length. The step up is the easy pose, and standing stays under the 6 N·m peak.

The long pair is the longest that can still plant that same tread at 6.5 kg. The hip stays at the standing height, 60 mm of straightening is left in the stance, and the plant moment is 6 N·m. Each link is 586.9 mm. The hip is 1113.8 mm over the foot. Each link is 18.4° off vertical. The angle between the links is 143.2°. The knee offset in the stance is 185.2 mm, and the stance moment is 5.91 N·m. The fold stop is 3.9°. A longer stick asks more than 6 N·m for the plant. Added weight does the same, so this length has no room above the 6.5 kg budget.

The drawings are `robot_dogs/artemis/leg_diagram-side_profile-short.pdf`, `leg_diagram-side_profile-medium.pdf`, and `leg_diagram-side_profile-long.pdf`.

explained simply: The calf is a 23 mm bone. The dog is budgeted at 6.5 kg. The paw clears a step by 30 mm, and each stance keeps 60 mm of straightening so the leg is not locked. The short sticks are the shortest that can still put a paw on the next step from the standing hip. Each stick is 176.8 mm, and the hip is 293.7 mm over the paw. The knee is bent to 112°, about the same crouch as Go-2's drawn stance. Standing takes 3.14 N·m, which is more than the 1.8 the motor can hold and less than the 6 N·m burst. The step up takes 3.49 N·m. The middle sticks are the ones where the lower bone hangs straight down onto the next step, so that step does not twist the knee. Each stick is 279.9 mm. Standing takes 4.02 N·m. The long sticks are the longest that can still make that step at 6.5 kg. Each stick is 586.9 mm, and the hip is 1113.8 mm over the paw. Standing takes 5.91 N·m, and the step up uses the whole 6 N·m burst. A longer stick, or a heavier dog, does not make the step.

### current

Each EduLite05 is budgeted at 7.4 A of battery current. Twelve actuators at that budget are 88.8 A. The JJN-90 is rated 90 A, which leaves 1.2 A on the fuse. The intelligence rail shares that fuse. Its pack current in `electrical/spice/artemis_electrical_system/` is 0.44 A at the nominal 44.4 V and about 0.49 A on a nearly empty pack, so the 1.2 A covers that rail and leaves margin. The rail study itself still places each actuator at 7.5 A, which fills the 90 A rating before the rail is added. This folder uses 7.4 A.

The shaft limits are unchanged. Peak torque is 6 N·m, the rated point is 1.8 N·m at 100 rpm, and the phase peak is 11 A. At the actuator-rail voltages, 7.4 A is about 292 W on an empty pack (39.4 V), about 327 W at the nominal working voltage (44.2 V), and about 371 W on a full pack (50.2 V). A current check uses the empty-pack figure, because the same 7.4 A produces the least electrical power there. Shaft power is torque times shaft speed. The paired point is 1.8 N·m at 100 rpm, which is about 19 W. The 6 N·m peak is a slow, brief push and is not taken at 100 rpm. Actuator efficiency is not stated. Shaft power above the empty-pack electrical power fails at any efficiency. The 19 W point is below that power and waits on a measured efficiency. The twelve battery currents are summed at each instant of the gait, and the fuse sees that sum plus the intelligence rail.

explained simply: 7.4 A stays. Twelve motors at that budget are 88.8 A, and the 90 A fuse still has 1.2 A for the computer. The same 7.4 A makes the least power when the battery is nearly empty, about 292 W, so that is the tight case. The push and the speed that belong together are 1.8 N·m at 100 rpm, about 19 W. The 6 N·m push is only for a short, slow moment. The 19 W point fits inside 292 W, and it still waits on a measured efficiency before it can pass.

### weight

The fixed weight is at least the sum of every device on the dog whose specification states a weight. That account is in `mechanical/README.md`. The sum is 4510 g. The actuator tolerance of ±3 g and the pack tolerance of ±2 g move it by ±40 g, so a check starts from 4550 g. The antispark switch, the MPU6050, the four FSR402 sensors, the wire, the LD19 cable, the D430 flat cable, the printed parts, and the fasteners sit outside that sum. Each one raises the weight when it is known.

The weight budget is 6.5 kg. The parts floor is 4550 g, so 1950 g remains for the unweighed parts and the printed structure. The three leg lengths are checked at 6.5 kg. Structure past that budget fails the check even when hip torque is still under 6 N·m and each actuator is still under 7.4 A.

explained simply: Known parts add up to 4510 g. The check of those parts starts at 4550 g so the heavy side of the motor and battery tolerances is included. The budget for the whole dog is 6.5 kg, which leaves 1950 g for the switch, the sensor board, the foot sensors, the wire, the cables, the printed bones, and the screws. The three leg lengths are all checked at that full 6.5 kg.

### check

A walk is a path of the body and the feet. The joint angles are the angles that put the feet on that path. Static hip torque is that foot's share of the design's weight, times the horizontal distance from the hip to the foot. Static knee torque is that foot's force times the horizontal distance from the knee to the line of the foot force. In the stance above, that distance is the knee offset. Torque above 6 N·m at either joint fails the pose. Joint speed follows from the foot velocity along the path. Shaft power is that torque times that speed, taken at a torque and a speed the actuator can produce together. It is compared with the electrical power of 7.4 A at the bus voltage of that pose, and 292 W is the tight case. The paired rating used for that comparison is 1.8 N·m at 100 rpm, about 19 W. The twelve currents in that instant are summed with the intelligence rail and compared with 90 A. A force along the wood greater than 0.659 times the force into the wood slips the foot.

The same check is then run on the stair. The foot path has to clear an 8 in riser by 30 mm and land one tread depth, 11 in, onto the next wooden tread. A design that completes the flight and still trots is preferred. A design that trots and does not complete the flight is accepted. The foot force available in either check is 6 N·m divided by the leg length of that design.

explained simply: A trot is a path of the body and the feet, with two paws down. The joint angles put the feet on that path. The hip question is that foot's share of the weight times how far the paw sits ahead of or behind the hip. The knee question is that same force times how far the knee sits out from the line through the paw. Over 6 N·m at either joint fails that pose. Motor speed comes from how fast the paw moves. Power uses a push and a speed the motor can do together, and 1.8 N·m at 100 rpm is the pair on the sticker. All twelve motor currents plus the computer are compared with 90 A. The paw slips if it shoves along the wood harder than 0.659 times the push into the wood. The stair test is the same check. The paw has to clear the 8 inch rise by 30 mm and land 11 inches forward. Finishing the stairs is preferred. A dog that keeps the two-paw trot and does not finish the stairs still passes.

## research

The dogs are in `robot_dogs/`: `artemis/`, `spot/`, `anymal-2016/`, `anymal-b/`, `anymal-c/`, `anymal-d/`, `go-2/`, `cheetah-3/`, and `cheetah-mini/`. Each folder carries `specifications.md`. A missing figure is written as "not stated." Hip distances are the front-to-back and side-to-side spans of the abduction hips. The flexion hips sit farther out by the abduction link. Joint figures are torques.

explained simply: These folders are a sticker collection for the other dogs. A missing number stays "not stated." Artemis's motors are 6 N·m at the short peak. The other dogs are stronger: Spot around 45 N·m, Mini Cheetah around 17 N·m at the hip, Go2 around 24 to 36 N·m, the 2016 ANYmal around 40 N·m, and Cheetah 3 around 230 N·m. The file writes that down and does not borrow their climbs.

## TODO

### Speed and distance

These wait until a learned policy trots on the hard wood. Write down the speed it held and the distance it covered. Later policies are judged on that same line.
