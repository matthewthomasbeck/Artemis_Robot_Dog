## diagnostics

`diagnostics.py` is the reading `gateway/stream/` posts to `cloud/backend/`. It describes the desktop models. Their frames and their results stay on the gateway network, on the way between `embedded/` and this folder.

## commands

`command.py` accepts a command from `gateway/stream/` whose target is inference.

## relationships

`inference/` is where model(s) can optionally run on the desktop. It receives camera frames from `embedded/` through `gateway/`, runs those models, and sends the results back through `gateway/` to `embedded/`. The gait adjustment model runs on a TPU in `embedded/` and stays there. Camera fusion of the regular camera, the thermal camera, and the depth camera stays off the robot Pi. This folder is one possible home for that fuse code. `gateway/` is the other. The desktop exchange stays on the gateway Pi's network. Diagnostics and commands are the only inference traffic that continues up through `cloud/backend/`. A person watches the regular camera stream and the JSON stream, and sends commands, through `cloud/frontend/` and `cloud/backend/`.
