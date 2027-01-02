// Copy to src/pet_config.h and edit. Keep that copy private: it holds your Wi-Fi password.
// Left empty, the pet stays off the network; faces, touch and motion still run.
#pragma once

#define WIFI_SSID ""      // your 2.4 GHz network name
#define WIFI_PASSWORD ""  // your network password

// Your own server. It gets a POST with a 16 kHz, 16-bit, mono WAV and must answer 200 with the same kind,
// with a Content-Length, 20 seconds or shorter. AI provider keys belong on that server, never here.
// http:// sends your voice unencrypted, so use it only on a network you trust.
#define SERVER_URL ""     // like "http://YOUR-SERVER:8000/talk"
#define SERVER_CA ""      // needed for https:// : the root certificate in PEM form

#define NAME_TEXT ""      // shown under the face, 15 characters at most
#define SPEAKER_VOLUME 70     // 0 to 100
#define SCREEN_BRIGHTNESS 128 // 0 to 255; lower runs cooler
