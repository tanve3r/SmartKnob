#pragma once
/// HTTP upload of new firmware over Wi-Fi: POST /ota with the token the app received over
/// Bluetooth. Only reachable by someone who has that token.
void webServiceStart();
const char *webServiceOtaToken();
