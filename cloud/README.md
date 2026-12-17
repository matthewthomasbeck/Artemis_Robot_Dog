## backend

This folder holds the PHP API, written with Laravel, on a small EC2 instance. The files are in `backend/`. `CheckCognitoToken` checks a person's login and the gateway Pi's machine login. `Robot` and `RobotController` record which account owns which dog. `SessionTicketController` gives that account permission to watch one dog. `PreviewController` takes the regular camera stream from `gateway/` and serves it. `TelemetryController` takes the JSON stream, sensor and actuator readings from `embedded/onboard/` plus diagnostics from `inference/`, and serves that too. `CommandController` accepts a command whose target is `onboard` or `inference`, and `gateway/` pulls it. Desktop model frames stay on the gateway Pi. The gait adjustment model runs on a TPU in `embedded/`.

## frontend

This folder holds the control website, built with React, TypeScript, Vite, and Tailwind CSS. The files are in `frontend/`. The same site changes layout for a computer, a phone, a tablet, or a TV. `Login` is the Cognito login for a person. `client.ts` then asks `backend/` which dogs that account may use, opens the camera stream and the JSON stream, and sends a command aimed at `embedded/onboard/` or at `inference/`. `VideoPanel` shows the camera stream. `TelemetryPanel` shows the JSON stream. `DriveControls` is the command control. `backend/` passes that command on to `gateway/`.

## infrastructure

This folder holds the AWS resources for the control site, kept separate from matthewthomasbeck.com. `frontend.tf` is Amplify Hosting. Amplify serves the built website at an `amplifyapp.com` address over HTTPS, and the personal site opens that address from a button. The control site has no domain name of its own. `cognito.tf` is a user pool used only by this site, with a login for people and a machine login for the gateway Pi. `backend.tf` is one small EC2 instance with an Elastic IP, fronted by CloudFront so the API has HTTPS. That instance is sized for login, command passing, the regular camera stream, and the JSON stream. The gateway Pi, which is not an AWS machine, carries the heavier local streams. `example/infrastructure/` shows these empty files. `.env.example` lists the value names, and the real addresses and passwords stay in `.env`, which git ignores.

## relationships

`cloud/backend/` receives the regular camera stream and the JSON stream from `gateway/`, and `cloud/frontend/` shows both. A command travels from `cloud/frontend/` to `cloud/backend/` to `gateway/`, and then to `embedded/onboard/` or to `inference/`. When model(s) run on the desktop, their frames and results travel through `gateway/` and stay off this EC2 instance. Their diagnostics ride the JSON stream. The gait adjustment model runs on a TPU in `embedded/`. `cloud/infrastructure/` is the small EC2 instance, the Amplify site, and this site's own Cognito pool.
