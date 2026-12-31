## network

This folder holds the WiFi access point that the robot and the desktop join. `embedded/` and `inference/` meet on this network. The access point is Linux networking, and the kernel carries traffic between them. Model(s) can optionally run on the desktop. The gait adjustment model runs on a TPU in `embedded/`. Website login stays on the EC2 instance, in PHP.

## stream

This folder holds a long-running Python program. The kernel already forwards camera frames between the robot and the desktop, so this program stays off that path. `robot.py` takes the regular camera frame and the sensor and actuator reading from `embedded/onboard/`, and returns a command whose target is onboard. Thermal and depth frames stay on this local network. `inference.py` takes diagnostics from `inference/` and returns a command whose target is inference. `uplink.py` sends the frame and the JSON reading to `cloud/backend/`. `downlink.py` reads the next command. `auth.py` is the Cognito machine login. `main.py` runs that loop. The gait adjustment model runs on a TPU in `embedded/`, so that result stays on the robot. Camera fusion for the operator stays off the robot Pi. This folder is one possible home for that fuse code. `inference/` is the other. The EC2 instance receives the regular camera stream and the JSON stream.

## relationships

`gateway/` is the way `embedded/` and `inference/` communicate when model(s) run on the desktop. The kernel forwards camera frames from `embedded/` to `inference/`, and those results back to `embedded/`. The gait adjustment model runs on a TPU in `embedded/` and stays there. Camera fusion of the regular camera, the thermal camera, and the depth camera stays off the robot Pi. The fuse code can live here or in `inference/`. The Python program in `stream/` sends the regular camera stream and the JSON stream to `cloud/backend/`, which hands both to `cloud/frontend/`. The JSON stream carries sensor and actuator readings from `embedded/onboard/` and diagnostics from `inference/`. A command from that person travels from `cloud/frontend/` to `cloud/backend/` to `stream/`, and then to `embedded/onboard/` or to `inference/`.
