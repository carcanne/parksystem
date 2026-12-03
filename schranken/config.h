#pragma once

#define AP_SSID     "Parksystem"
#define AP_PASSWORD "parksystem"

#define AP_IP 192, 168, 42, 1
#define SUBNET_MASK 255, 255, 255, 0

#define HOSTNAME "schranken"

#define KASSE_HOST "192.168.42.2"
#define KASSE_PORT 80

#define KASSE_TIMEOUT_MS 2000
// Nach einem Fehler wird die Kasse für die Fahrzeugliste so lange nicht mehr gefragt.
#define KASSE_PAUSE_NACH_FEHLER_MS 10000

#define ENTRY_SERVO_PIN 8
#define EXIT_SERVO_PIN  9
#define ENTRY_LED_PIN   14
#define EXIT_LED_PIN    15

#define ANGLE_CLOSED 90
#define ANGLE_OPEN   0

#define BARRIER_OPEN_MS 5000

#define SERIAL_BAUD 115200
#define WLAN_NEUER_VERSUCH_MS 1000
// Selbsttest beim Start: jede Schranke so lange offen bzw. Pause dazwischen.
#define SELBSTTEST_SCHRITT_MS 1000
