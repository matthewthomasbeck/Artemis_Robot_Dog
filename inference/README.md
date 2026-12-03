## relationships

`inference/` receives camera frames from `embedded/` through `bridge/`, runs the model, and sends the result back through `bridge/` to `embedded/`. That exchange stays on the bridge Pi's network. A person watches a regular frame and sends commands through `cloud/frontend/` and `cloud/backend/`. Those two stay off the path between `inference/` and `embedded/`.
