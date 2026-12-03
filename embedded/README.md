## relationships

`embedded/` is the robot. `bridge/` carries its camera frames to `inference/` and brings the model's results back. `bridge/` also sends one regular frame onward to `cloud/backend/`, and `cloud/frontend/` shows that frame, so a person sees what the robot sees. A command from that person arrives along `cloud/frontend/` to `cloud/backend/` to `bridge/` to `embedded/`.
