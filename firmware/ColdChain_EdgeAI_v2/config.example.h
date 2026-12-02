#ifndef COLD_CHAIN_CONFIG_H
#define COLD_CHAIN_CONFIG_H

/*
  Copy this file to config.h in the same folder before compiling:
    cp config.example.h config.h
  config.h is listed in .gitignore so your Wi-Fi & Ubidots credentials
  are never committed to GitHub.
*/

#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"

#define UBIDOTS_TOKEN           "YOUR_UBIDOTS_TOKEN"
#define UBIDOTS_DEVICE_LABEL    "cold-chain-node-01"
#define UBIDOTS_HOST            "industrial.api.ubidots.com"
#define UBIDOTS_PORT            8883

// Hardware pin layout: 1 = single-side ESP32 left column (GPIO 26/25/33/32)
#define USE_ONE_SIDE_LEFT_PINS  1

// Optional local alert outputs (set to -1 to disable)
#define ALERT_LED_PIN           2    // Built-in ESP32 blue LED
#define ALERT_BUZZER_PIN        -1   // Wire active buzzer (e.g. GPIO 14) when ready

// Transparent indoor GPS fallback when lab roof blocks satellites
#define ENABLE_DEMO_GPS_FALLBACK 1
#define DEMO_FALLBACK_LAT        12.921453
#define DEMO_FALLBACK_LNG        77.502726

#endif  // COLD_CHAIN_CONFIG_H
