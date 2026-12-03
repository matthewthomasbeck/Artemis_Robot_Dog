## network

This folder holds the WiFi access point that the robot and the desktop join. `embedded/` and `inference/` meet on this network. The access point carries their traffic. The model runs on the desktop, and website login stays on the EC2 instance.

## stream

This folder holds the program that moves frames and results. It takes the camera stream from the robot and gives it to the desktop, then carries the desktop's result back to the robot. It can keep several of those streams moving at once. It also lifts one regular frame from the camera stream and sends that frame to `cloud/backend/` for a person to watch. The EC2 instance receives that one frame, and the rest of the streams stay here.

## relationships

`bridge/` is the way `embedded/` and `inference/` communicate. Camera frames go from `embedded/` through `stream/` to `inference/`, and the model's result returns through `stream/` to `embedded/`. `stream/` also sends a regular frame to `cloud/backend/`, which hands it to `cloud/frontend/` so a person can see what `embedded/` sees. A command from that person travels from `cloud/frontend/` to `cloud/backend/` to `bridge/` to `embedded/`.
