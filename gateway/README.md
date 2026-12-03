## network

This folder holds the WiFi access point that the robot and the desktop join. `embedded/` and `inference/` meet on this network. The access point carries their traffic. Model(s) can optionally run on the desktop. The gait adjustment model runs on a TPU in `embedded/`. Website login stays on the EC2 instance.

## stream

This folder holds the program that moves frames and results. It takes the camera stream from the robot and gives it to the desktop when a model runs there, then carries that result back to the robot. It can keep several of those streams moving at once. The gait adjustment model runs on a TPU in `embedded/`, so that result stays on the robot. It also lifts one regular frame from the camera stream and sends that frame to `cloud/backend/` for a person to watch. The EC2 instance receives that one frame, and the rest of the streams stay here.

## relationships

`gateway/` is the way `embedded/` and `inference/` communicate when model(s) run on the desktop. Camera frames go from `embedded/` through `stream/` to `inference/`, and those results return through `stream/` to `embedded/`. The gait adjustment model runs on a TPU in `embedded/` and stays there. `stream/` also sends a regular frame to `cloud/backend/`, which hands it to `cloud/frontend/` so a person can see what `embedded/` sees. A command from that person travels from `cloud/frontend/` to `cloud/backend/` to `gateway/` to `embedded/`.
