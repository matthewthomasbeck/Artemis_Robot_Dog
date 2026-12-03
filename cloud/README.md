## backend

This folder holds the PHP API, written with Laravel, on a small EC2 instance. It checks each Cognito token, stores which account owns which dog, and accepts the regular camera frame that `bridge/` sends up for a person to watch. Drive commands from `frontend/` pass through here on their way to `bridge/`. The streams the desktop uses for inference stay on the bridge Pi, which is sized for several of them at once. `example/backend/` shows the empty layout: `routes/api.php` for account calls, `routes/channels.php` for commands passed to the bridge, `app/Http/Middleware/CheckCognitoToken.php` for the login check, `app/Http/Controllers/PreviewController.php` for the frame from the bridge, and `app/Http/Controllers/SessionTicketController.php` for permission to watch that frame.

## frontend

This folder holds the control website, built with React, TypeScript, Vite, and Tailwind CSS. The same site changes layout for a computer, a phone, a tablet, or a TV. A person logs in through Cognito, and the page then asks `backend/` which dogs and commands that account may use. `src/api/client.ts` is the piece that calls the API. The video panel shows the regular frame `backend/` received from `bridge/`. The drive controls send a command to `backend/`, which passes it on to `bridge/`. `example/frontend/` shows the empty layout: `index.html` and `src/main.tsx` start the Vite app, and `src/auth/Login.tsx`, `src/video/VideoPanel.tsx`, `src/control/DriveControls.tsx`, and `src/api/client.ts` are the four parts of the page.

## infrastructure

This folder holds the AWS resources for the control site, kept separate from matthewthomasbeck.com. `frontend.tf` is Amplify Hosting. Amplify serves the built website at an `amplifyapp.com` address over HTTPS, and the personal site opens that address from a button. The control site has no domain name of its own. `cognito.tf` is a user pool used only by this site, with a login for people and a machine login for the bridge Pi. `backend.tf` is one small EC2 instance with an Elastic IP, fronted by CloudFront so the API has HTTPS. That instance is sized for login, command passing, and the single preview frame. The bridge Pi, which is not an AWS machine, carries the heavier local streams. `example/infrastructure/` shows these empty files. `.env.example` lists the value names, and the real addresses and passwords stay in `.env`, which git ignores.

## relationships

`cloud/backend/` receives one regular frame from `bridge/` and `cloud/frontend/` shows it, so a person can see what `embedded/` sees. A command travels from `cloud/frontend/` to `cloud/backend/` to `bridge/` to `embedded/`. Frames and results between `embedded/` and `inference/` travel through `bridge/` and stay off this EC2 instance. `cloud/infrastructure/` is the small EC2 instance, the Amplify site, and this site's own Cognito pool.
