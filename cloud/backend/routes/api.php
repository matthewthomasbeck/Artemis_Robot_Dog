<?php

// Person token, from CheckCognitoToken::person:
//   GET  /dogs                              RobotController::index
//   POST /dogs/{dog}/session                SessionTicketController::issue
//   GET  /dogs/{dog}/preview                PreviewController::show
//   GET  /dogs/{dog}/telemetry              TelemetryController::show
//   POST /dogs/{dog}/commands               CommandController::store
//
// Machine token, from CheckCognitoToken::machine, the gateway Pi:
//   POST /dogs/{dog}/preview                PreviewController::store
//   POST /dogs/{dog}/telemetry              TelemetryController::store
//   GET  /dogs/{dog}/commands               CommandController::pull
