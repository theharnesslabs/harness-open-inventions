// Copy to src/echonote_config.h and edit. Keep that copy private and out of Git.
// Ask before you record other people. The law may require their consent.
#pragma once

// Sync sends notes to your own server, and only when you click the side button.
// It uses PUT and DELETE on SERVER_URL/<note name>.
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define SERVER_URL "YOUR_SERVER_URL"      // must start with https://
#define SERVER_TOKEN "YOUR_DEVICE_TOKEN"  // for your server only, never an AI provider key
#define SERVER_CA "YOUR_CA_CERTIFICATE"   // PEM text that proves the server is yours

// 1: notes are encrypted on the card, and only Sync gives you playable copies.
//    Erasing the board erases the key, and unsynced notes are lost.
// 0: plain WAV files that anyone with the card can play. Use it for bench tests.
#define ENCRYPT_NOTES 1

#define MAX_NOTE_MINUTES 10  // 1 to 60
#define MIC_GAIN 4           // 0 to 7

// Battery volts divided by GPIO4 volts, times 100. Measure both. 0 means not measured.
#define BATTERY_DIVIDER_X100 0

// The clock: open the USB serial monitor at 115200 and send T2027-01-01 09:30:00
