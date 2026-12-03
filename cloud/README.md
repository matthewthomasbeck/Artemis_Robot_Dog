## backend

This folder holds the PHP API, written with Laravel. It checks each Cognito token, stores which account owns which dog, and issues a short-lived ticket for a control session. `frontend/` calls this API for permissions. The Pi connects with its own machine credential, and live drive commands arrive on a standing channel. The media relay carries the video, and the ticket from this API is what grants access to that relay. `example/backend/` shows the empty layout: `routes/api.php` for account calls, `routes/channels.php` for the live command channel, `app/Http/Middleware/CheckCognitoToken.php` for the login check, and `app/Http/Controllers/SessionTicketController.php` for the ticket.

## frontend

This folder holds the control website, built with React, TypeScript, Vite, and Tailwind CSS. The same site changes layout for a computer, a phone, a tablet, or a TV. A person logs in through Cognito, and the page then asks `backend/` which dogs and commands that account may use. `src/api/client.ts` is the piece that calls the API. The video panel plays the relay stream, and the drive controls send commands on the standing channel. `example/frontend/` shows the empty layout: `index.html` and `src/main.tsx` start the Vite app, and `src/auth/Login.tsx`, `src/video/VideoPanel.tsx`, `src/control/DriveControls.tsx`, and `src/api/client.ts` are the four parts of the page.

## infrastructure

This folder holds the Cognito user pool and the settings for the media relay. `backend/` trusts tokens from that pool, and `frontend/` sends logins there. The relay forwards video after `backend/` has issued a ticket. `example/` shows the website and the API, which are the two programs that use these settings.
