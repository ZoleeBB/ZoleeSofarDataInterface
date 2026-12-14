#pragma once
// Copy to local_config.h (ignored). Never commit credentials.
#define Z_WIFI_SSID ""
#define Z_WIFI_PASSWORD ""
#define Z_API_TOKEN "" // >=32 random characters; no network services without it.
#define Z_IP "192.168.2.7" // ONLY after removing old logger; unique static address.
#define Z_NETMASK "255.255.255.0"
#define Z_ALLOWED_CLIENT "192.168.2.10" // Loxone / trusted controller for Modbus TCP
#define Z_ALLOWED_CLIENT2 "0.0.0.0" // optional, disabled
#define Z_ALLOWED_CLIENT3 "0.0.0.0" // optional, disabled
// DO NOT enable until exact logger port interface + pinout confirmed.
#define Z_UART_CONFIRMED 0
// Enable ONLY after commissioning the exact inverter firmware + battery profile.
// No raw Modbus writes are ever forwarded.
#define Z_SOC_WRITES 0
#define Z_BATTERY_ID 0
#define Z_OLED 1
#define Z_OLED_ADDR 0x3C
#define Z_OLED_CONTRAST 64
