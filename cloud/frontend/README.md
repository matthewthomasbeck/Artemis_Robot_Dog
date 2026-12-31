## page

`index.html` and `src/main.tsx` start the Vite app. `src/App.tsx` is the page. It changes layout for a computer, a phone, a tablet, or a TV. `src/auth/Login.tsx` is the Cognito login for a person.

## api

`src/api/client.ts` calls `cloud/backend/` with the person token. `dogs` lists the account's dogs. `session` asks permission to watch one dog. `preview` and `telemetry` open the two streams. `command` sends one command, aimed at `onboard` or `inference`.

## panels

`src/video/VideoPanel.tsx` shows the regular camera stream. A fused view of the regular camera, the thermal camera, and the depth camera is a later panel. That fusion is built off the robot, on `gateway/` or on `inference/`. The website toggles the view and can shift one camera against another. `src/telemetry/TelemetryPanel.tsx` shows the sensor, actuator, and inference diagnostics. `src/control/DriveControls.tsx` is the command control.

## relationships

A person logs in, picks a dog, and receives a session ticket. The video panel and the telemetry panel then read the streams `gateway/` posted. A fused camera view, when it exists, is built off the robot and can join that video panel. A command travels from `DriveControls` to `cloud/backend/` to `gateway/`, and then to `embedded/onboard/` or to `inference/`.
