#pragma once

#define WIFI_SSID     "Parksystem"
#define WIFI_PASSWORD "parksystem"

#define KASSE_IP    192, 168, 42, 2
#define GATEWAY_IP  192, 168, 42, 1
#define SUBNET_MASK 255, 255, 255, 0

#define HOSTNAME "kasse"

#define TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"

#define MAX_VEHICLES 50

#define SERIAL_BAUD 115200
#define WLAN_WARTEN_MS 500

// WLAN-Überwachung in loop(): Verbindung alle 5 s prüfen, nach 30 s ohne WLAN neu verbinden.
#define WLAN_PRUEFINTERVALL_MS     5000
#define WLAN_NEU_VERBINDEN_NACH_S  30
