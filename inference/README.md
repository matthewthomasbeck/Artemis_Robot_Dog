## relationships

`inference/` is where model(s) can optionally run on the desktop. It receives camera frames from `embedded/` through `bridge/`, runs those models, and sends the results back through `bridge/` to `embedded/`. The gait adjustment model runs on a TPU in `embedded/` and stays there. The desktop exchange stays on the bridge Pi's network. A person watches a regular frame and sends commands through `cloud/frontend/` and `cloud/backend/`. Those two stay off the path between `inference/` and `embedded/`.
