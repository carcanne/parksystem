#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <SimpleMDNS.h>

#include <string>

#include "config.h"
#include "schranken_page.h"
#include "durchfahrt.h"
#include "servo_schranke.h"
#include "http_kasse.h"
#include "arduino_uhr.h"

// Produktive Abhängigkeiten, über den Konstruktor an die Logik übergeben.
ServoSchranke einfahrtsSchranke(ENTRY_SERVO_PIN, ENTRY_LED_PIN);
ServoSchranke ausfahrtsSchranke(EXIT_SERVO_PIN, EXIT_LED_PIN);
HttpKasse httpKasse;
ArduinoUhr uhr;

Durchfahrt einfahrt(Richtung::Einfahrt, einfahrtsSchranke, httpKasse, uhr);
Durchfahrt ausfahrt(Richtung::Ausfahrt, ausfahrtsSchranke, httpKasse, uhr);

WebServer server(80);

void reply(int status, const char* type, const String& content) {
  server.send(status, type, content);
  WiFiClient& client = server.client();
  while (client.available()) client.read();
  client.stop();
}

void sendJson(int status, const String& json) {
  reply(status, "application/json; charset=utf-8", json);
}

// Simulierte Kamera: die Weboberfläche liefert das Kennzeichen, die Logik entscheidet.
void handlePassage(Durchfahrt& durchfahrt) {
  Antwort antwort = durchfahrt.fahrzeugErkannt(server.arg("plate").c_str(), server.arg("epoch").c_str());
  sendJson(antwort.status, String(antwort.json.c_str()));
}

void handleEntry() { handlePassage(einfahrt); }
void handleExit() { handlePassage(ausfahrt); }

void handleVehicles() {
  static unsigned long lastFailure = 0;
  static bool failed = false;
  if (failed && millis() - lastFailure < KASSE_PAUSE_NACH_FEHLER_MS) {
    sendJson(503, VERBINDUNGSFEHLER);
    return;
  }
  String body;
  int code = httpKasse.get("/api/vehicles", body);
  failed = code != 200;
  if (failed) {
    lastFailure = millis();
    sendJson(503, VERBINDUNGSFEHLER);
    return;
  }
  sendJson(200, body);
}

void handleBarriers() {
  String json = "{\"entry\":";
  json += einfahrt.istOffen() ? "true" : "false";
  json += ",\"exit\":";
  json += ausfahrt.istOffen() ? "true" : "false";
  json += "}";
  sendJson(200, json);
}

void handlePage() {
  reply(200, "text/html; charset=utf-8", SCHRANKEN_PAGE);
}

void printAddress() {
  Serial.print("WLAN \"" AP_SSID "\", Schranken erreichbar unter http://");
  Serial.println(WiFi.softAPIP());
  Serial.println("Kasse erwartet unter http://" KASSE_HOST);
}

void startAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.setHostname(HOSTNAME);
  IPAddress ip(AP_IP);
  WiFi.softAPConfig(ip, ip, IPAddress(SUBNET_MASK));
  while (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.println("WLAN konnte nicht geöffnet werden, neuer Versuch ...");
    delay(WLAN_NEUER_VERSUCH_MS);
  }
  printAddress();
  digitalWrite(LED_BUILTIN, HIGH);
}

void selfTest() {
  for (Durchfahrt* durchfahrt : {&einfahrt, &ausfahrt}) {
    delay(SELBSTTEST_SCHRITT_MS);
    durchfahrt->oeffnen();
    delay(SELBSTTEST_SCHRITT_MS);
    durchfahrt->schliessen();
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  pinMode(LED_BUILTIN, OUTPUT);
  einfahrtsSchranke.begin();
  ausfahrtsSchranke.begin();
  einfahrt.schliessen();
  ausfahrt.schliessen();
  selfTest();
  startAccessPoint();
  MDNS.begin(HOSTNAME);

  server.on("/", HTTP_GET, handlePage);
  server.on("/api/entry", HTTP_POST, handleEntry);
  server.on("/api/exit", HTTP_POST, handleExit);
  server.on("/api/vehicles", HTTP_GET, handleVehicles);
  server.on("/api/barriers", HTTP_GET, handleBarriers);
  server.onNotFound([]() { reply(404, "text/plain; charset=utf-8", "Nicht gefunden"); });
  server.begin();
}

// Zeigt die Adresse erneut, sobald ein serieller Monitor geöffnet wird.
void adresseBeiNeuemMonitorZeigen() {
  static bool serialWasOpen = false;
  if (Serial && !serialWasOpen) printAddress();
  serialWasOpen = Serial;
}

void loop() {
  server.handleClient();
  MDNS.update();
  einfahrt.update();
  ausfahrt.update();
  adresseBeiNeuemMonitorZeigen();
}
