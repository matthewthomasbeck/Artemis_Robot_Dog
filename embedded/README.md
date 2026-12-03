## relationships

`embedded/` is the robot. A modified TPU onboard runs the gait adjustment model here. Model(s) can optionally run on the desktop, and `bridge/` carries camera frames to `inference/` and brings those results back. `bridge/` also sends one regular frame onward to `cloud/backend/`, and `cloud/frontend/` shows that frame, so a person sees what the robot sees. A command from that person arrives along `cloud/frontend/` to `cloud/backend/` to `bridge/` to `embedded/`.
