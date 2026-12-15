## network

This folder holds the WiFi access point that the robot and the desktop join. `embedded/` and `inference/` meet on this network. The access point is Linux networking, and the kernel carries traffic between them. Model(s) can optionally run on the desktop. The gait adjustment model runs on a TPU in `embedded/`. Website login stays on the EC2 instance, in PHP.

## stream

This folder holds a long-running Python program. The kernel already forwards camera frames between the robot and the desktop, so this program stays off that path. `robot.py` takes one regular frame from `embedded/onboard/` and returns one command. `uplink.py` sends that frame to `cloud/backend/`. `downlink.py` reads the command that `cloud/backend/` has waiting. `auth.py` is the Cognito machine login. `main.py` runs that loop. The gait adjustment model runs on a TPU in `embedded/`, so that result stays on the robot. The EC2 instance receives that one frame.

## relationships

`gateway/` is the way `embedded/` and `inference/` communicate when model(s) run on the desktop. The kernel forwards camera frames from `embedded/` to `inference/`, and those results back to `embedded/`. The gait adjustment model runs on a TPU in `embedded/` and stays there. The Python program in `stream/` sends a regular frame to `cloud/backend/`, which hands it to `cloud/frontend/` so a person can see what `embedded/` sees. A command from that person travels from `cloud/frontend/` to `cloud/backend/` to `stream/` to `embedded/`.
