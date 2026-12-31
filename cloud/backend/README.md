## auth

`app/Http/Middleware/CheckCognitoToken.php` checks two logins from this site's user pool. `person` is a person on the website. `machine` is the gateway Pi. `app/Models/Robot.php` records which account owns which dog. `RobotController` lists that account's dogs. `SessionTicketController` issues permission to watch one dog.

## streams

`PreviewController` accepts the regular camera stream from `gateway/` and serves it to a person who holds a session ticket. `TelemetryController` does the same for the JSON stream: sensor and actuator readings from `embedded/onboard/`, and diagnostics from `inference/`. `routes/channels.php` names those two streams. Thermal frames, depth frames, and desktop model frames stay on the gateway network. Camera fusion of those local frames stays off the robot Pi, on `gateway/` or on `inference/`.

## commands

`CommandController` stores a command from the website and gives it to `gateway/` on the machine login. The command names `onboard` or `inference`. `routes/api.php` is the list of these calls.

## relationships

A person logs in through Cognito, receives a session ticket, and then watches `preview` and `telemetry`. A command travels from `CommandController` to `gateway/stream/` to either `embedded/onboard/` or `inference/`. The gateway posts `preview` and `telemetry` with its machine token.
