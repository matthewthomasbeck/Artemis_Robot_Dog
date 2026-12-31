## multi-threaded architecture

There will most definitely need to be multiple threads; in my mind, I think that there at least needs to be a separation between the whatever loop is needed for the state machine to send/receive
commands from the gateway, (n * needed video feeds) loops to send video streams to the gateway (not all cameras are as fast), a loop that takes in sensor data and updates stale data as quickly as
realistically possible (the RATE variable in artemis.yaml could be this), and the gait-adjustment loop that loops as fast as the NCS2 can realistically handle.



## requirements

Some cameras resolution will need to be intentionally 'dumbed-down' for the gait adjustment model and its loop/thread, namely the realsense depth camera, while also allowing me to send the full resolution
feed to the gateway should I want the inference/ directory or the cloud/frontend/ directory to utilize it. 

Another requirement is I want to send diagnostics at all times to the cloud/frontend/ so the user can always see useful information like if all four pressure sensors are touching the ground, the current
positions of all actuators, the gyroscope/accelerometer data, etc.

Visually, it may be incredibly cool to see the night vision + thermal + depth cameras all at the same time. This should be toggle-able by the user via the website should they desire to fuse, as well as
giving the user some kind of way to shift/distort the cameras (within reason) as the sensor fusion is not perfect. IR + thermal is a must, but if the CPU doesn't get too hot, then I might add the
depth camera. Regardless, I am begining to think that given the scope of commands, that there needs to be some kind of written command code.
