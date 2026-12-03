#pragma once

// Logik der Kasse: Einfahrt, Gebühr, Zahlung, Ausfahrt. Ruft keine Hardware- oder
// Netzwerkfunktionen auf; Speicher, Uhr und Log werden über den Konstruktor übergeben.

#include <ctype.h>
#include <stdlib.h>
#include <time.h>

#include <string>
#include <vector>

#include "fahrzeugspeicher.h"
#include "log.h"
#include "parking_logic.h"
#include "uhr.h"

// Antwort an den Aufrufer: HTTP-Status und JSON {"ok":..,"code":..,"message":..}
struct Ergebnis {
  int status = 0;
  bool ok = false;
  std::string code;
  std::string meldung;
  std::string zusatz;  // weitere JSON-Felder, z.B. "vehicle":{...}

  std::string json() const {
    std::string json = "{\"ok\":";
    json += ok ? "true" : "false";
    json += ",\"code\":\"" + code + "\",\"message\":\"" + meldung + "\"";
    if (!zusatz.empty()) json += "," + zusatz;
    json += "}";
    return json;
  }
};

class Parkhaus {
 public:
  static constexpr long long UHR_GUELTIG_AB = 1700000000LL;
  static constexpr long MAX_TESTMINUTEN = 999999;

  Parkhaus(Fahrzeugspeicher& speicher, Uhr& uhr, Log& log)
      : speicher_(speicher), uhr_(uhr), log_(log) {}

  bool uhrGestellt() const { return uhr_.jetzt() > UHR_GUELTIG_AB; }

  Ergebnis uhrStellen(const std::string& epoch) {
    if (!stellen(epoch)) return fehler(400, "TIME", "Die übermittelte Uhrzeit ist ungültig.");
    return erfolg("Uhrzeit gestellt auf " + zeitText(uhr_.jetzt()) + ".");
  }

  // browserZeit: Uhrzeit der Schranken-Oberfläche; wird nur übernommen, wenn die
  // eigene Uhr noch nicht gestellt ist (z.B. nach einem Neustart der Kasse).
  Ergebnis einfahrt(const std::string& eingabe, const std::string& browserZeit) {
    std::string kennzeichen;
    Ergebnis abweisung;
    if (!kennzeichenLesen(eingabe, kennzeichen, abweisung)) return abweisung;

    if (!uhrGestellt()) stellen(browserZeit);
    if (!uhrGestellt()) {
      return fehler(503, "NO_TIME",
                    "Die Uhrzeit der Kasse ist nicht gestellt, eine Einfahrt ist nicht möglich. "
                    "Bitte die Kassen-Seite einmal öffnen.");
    }
    if (speicher_.finden(kennzeichen) != nullptr) {
      return fehler(409, "DUPLICATE",
                    "Das Fahrzeug " + kennzeichen + " steht bereits im Parkhaus.");
    }
    if (!speicher_.hinzufuegen({kennzeichen, uhr_.jetzt(), 0})) {
      return fehler(409, "FULL", "Das Parkhaus ist voll, bitte später wiederkommen.");
    }

    const Fahrzeug& fahrzeug = *speicher_.finden(kennzeichen);
    log_.info("Einfahrt " + kennzeichen + " um " + zeitText(fahrzeug.einfahrtUnixzeit));
    return erfolg("Willkommen! " + kennzeichen + " ist um " +
                      zeitText(fahrzeug.einfahrtUnixzeit) + " eingefahren.",
                  fahrzeugFeld(fahrzeug));
  }

  Ergebnis ausfahrt(const std::string& eingabe) {
    std::string kennzeichen;
    Ergebnis abweisung;
    Fahrzeug* fahrzeug = bekanntesFahrzeug(eingabe, kennzeichen, abweisung);
    if (fahrzeug == nullptr) return abweisung;

    if (!bezahlt(*fahrzeug)) return nichtBezahlt(*fahrzeug);

    log_.info("Ausfahrt " + kennzeichen);
    speicher_.entfernen(kennzeichen);
    return erfolg("Gute Fahrt! " + kennzeichen + " hat das Parkhaus verlassen.");
  }

  Ergebnis gebuehr(const std::string& eingabe) {
    std::string kennzeichen;
    Ergebnis abweisung;
    Fahrzeug* fahrzeug = bekanntesFahrzeug(eingabe, kennzeichen, abweisung);
    if (fahrzeug == nullptr) return abweisung;

    if (bezahlt(*fahrzeug)) {
      return erfolg("Die Gebühr für " + kennzeichen + " ist bezahlt (" +
                        chf(fahrzeug->bezahltRappen) + "), offener Betrag CHF 0.00.",
                    fahrzeugFeld(*fahrzeug));
    }

    std::string meldung =
        "Offener Betrag für " + kennzeichen + ": " + chf(offenRappen(*fahrzeug)) + ".";
    if (fahrzeug->bezahltRappen > 0) {
      meldung += " Bereits bezahlt: " + chf(fahrzeug->bezahltRappen) + ".";
    }
    return erfolg(meldung, fahrzeugFeld(*fahrzeug));
  }

  Ergebnis bezahlen(const std::string& eingabe) {
    std::string kennzeichen;
    Ergebnis abweisung;
    Fahrzeug* fahrzeug = bekanntesFahrzeug(eingabe, kennzeichen, abweisung);
    if (fahrzeug == nullptr) return abweisung;

    if (bezahlt(*fahrzeug)) {
      return fehler(409, "ALREADY_PAID",
                    "Die Gebühr für " + kennzeichen + " wurde bereits bezahlt (" +
                        chf(fahrzeug->bezahltRappen) + "), eine zweite Zahlung ist nicht möglich.",
                    fahrzeugFeld(*fahrzeug));
    }

    long betrag = offenRappen(*fahrzeug);
    fahrzeug->bezahltRappen += betrag;
    log_.info("Zahlung " + kennzeichen + ": " + chf(betrag));
    return erfolg(
        "Zahlung über " + chf(betrag) + " für " + kennzeichen + " bestätigt, Status bezahlt.",
                  fahrzeugFeld(*fahrzeug));
  }

  // Testfeld der Kassen-Seite: Einfahrtszeit auf "vor <minuten> Minuten" setzen.
  Ergebnis testzeit(const std::string& eingabe, const std::string& minutenEingabe) {
    std::string kennzeichen;
    Ergebnis abweisung;
    Fahrzeug* fahrzeug = bekanntesFahrzeug(eingabe, kennzeichen, abweisung);
    if (fahrzeug == nullptr) return abweisung;

    long minuten;
    if (!minutenLesen(minutenEingabe, minuten)) {
      return fehler(400, "MINUTES",
                    "Bitte die Minuten als ganze Zahl zwischen 0 und " +
                        std::to_string(MAX_TESTMINUTEN) + " eingeben.");
    }

    fahrzeug->einfahrtUnixzeit = uhr_.jetzt() - (long long)minuten * 60;
    return erfolg("Einfahrtszeit von " + kennzeichen + " auf vor " + std::to_string(minuten) +
                      " Minuten gesetzt, offener Betrag " + chf(offenRappen(*fahrzeug)) + ".",
                  fahrzeugFeld(*fahrzeug));
  }

  std::string fahrzeugliste() const {
    std::string json = "{\"ok\":true,\"now\":\"";
    json += uhrGestellt() ? zeitText(uhr_.jetzt()) : std::string("nicht synchronisiert");
    json += "\",\"vehicles\":[";
    bool erstes = true;
    for (const Fahrzeug& fahrzeug : speicher_.alle()) {
      if (!erstes) json += ",";
      json += fahrzeugJson(fahrzeug);
      erstes = false;
    }
    json += "]}";
    return json;
  }

  static std::string zeitText(long long epoch) {
    time_t t = (time_t)epoch;
    struct tm lokal;
    localtime_r(&t, &lokal);
    char buf[24];
    strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M:%S", &lokal);
    return buf;
  }

  static std::string chf(long rappen) {
    char buf[20];
    formatChf(rappen, buf, sizeof(buf));
    return buf;
  }

 private:
  static Ergebnis erfolg(const std::string& meldung, const std::string& zusatz = "") {
    return {200, true, "OK", meldung, zusatz};
  }
  static Ergebnis fehler(int status, const char* code, const std::string& meldung,
                         const std::string& zusatz = "") {
    return {status, false, code, meldung, zusatz};
  }

  static std::string trim(const std::string& s) {
    size_t anfang = s.find_first_not_of(" \t\r\n");
    size_t ende = s.find_last_not_of(" \t\r\n");
    return anfang == std::string::npos ? "" : s.substr(anfang, ende - anfang + 1);
  }

  // Testfeld: nur Ziffern, höchstens MAX_TESTMINUTEN. false bei ungültiger Eingabe.
  static bool minutenLesen(const std::string& eingabe, long& minuten) {
    std::string text = trim(eingabe);
    const size_t maxStellen = std::to_string(MAX_TESTMINUTEN).size();
    if (text.empty() || text.size() > maxStellen) return false;
    for (char c : text) {
      if (!isdigit((unsigned char)c)) return false;
    }
    minuten = atol(text.c_str());
    return true;
  }

  bool stellen(const std::string& epochText) {
    long long epoch = atoll(epochText.c_str());
    if (epoch < UHR_GUELTIG_AB) return false;
    uhr_.stellen(epoch);
    return true;
  }

  bool kennzeichenLesen(const std::string& eingabe, std::string& kennzeichen,
                        Ergebnis& abweisung) const {
    char buf[PLATE_LEN];
    switch (normalizePlate(eingabe.c_str(), buf, sizeof(buf))) {
      case PLATE_OK:
        kennzeichen = buf;
        return true;
      case PLATE_EMPTY:
        abweisung = fehler(400, "EMPTY", "Das Kennzeichen fehlt. Bitte ein Kennzeichen eingeben.");
        return false;
      case PLATE_NO_LETTERS:
        abweisung = fehler(
            400, "NO_LETTERS",
            "Das Kennzeichen enthält keine Buchstaben. Erwartet werden zwei Buchstaben "
            "und ein bis sechs Ziffern, z.B. AG 123456.");
        return false;
      default:
        abweisung = fehler(
            400, "FORMAT",
            "Das Kennzeichen hat ein ungültiges Format. Erwartet werden zwei Buchstaben "
            "und ein bis sechs Ziffern, z.B. AG 123456.");
        return false;
    }
  }

  Fahrzeug* bekanntesFahrzeug(const std::string& eingabe, std::string& kennzeichen,
                              Ergebnis& abweisung) {
    if (!kennzeichenLesen(eingabe, kennzeichen, abweisung)) return nullptr;
    Fahrzeug* fahrzeug = speicher_.finden(kennzeichen);
    if (fahrzeug == nullptr) {
      abweisung =
          fehler(404, "UNKNOWN",
                 "Das Fahrzeug " + kennzeichen + " ist unbekannt, es steht nicht im Parkhaus.");
    }
    return fahrzeug;
  }

  // Abweisung an der Ausfahrt; unterscheidet die erste Gebühr von einer Nachzahlung.
  Ergebnis nichtBezahlt(const Fahrzeug& fahrzeug) const {
    std::string offen = chf(offenRappen(fahrzeug));
    std::string grund;
    if (fahrzeug.bezahltRappen > 0) {
      grund = "Seit der Zahlung von " + chf(fahrzeug.bezahltRappen) +
              " hat eine weitere Stunde begonnen. Die Nachzahlung von " + offen;
    } else {
      grund = "Die Parkgebühr von " + offen;
    }
    return fehler(402, "UNPAID",
                  grund + " für " + fahrzeug.kennzeichen +
                      " ist noch offen. Bitte an der Kasse oder am Automaten bezahlen.",
                  "\"open\":\"" + offen + "\"");
  }

  long minuten(const Fahrzeug& fahrzeug) const {
    return parkedMinutes(fahrzeug.einfahrtUnixzeit, uhr_.jetzt());
  }
  long offenRappen(const Fahrzeug& fahrzeug) const {
    return openRappen(minuten(fahrzeug), fahrzeug.bezahltRappen);
  }
  bool bezahlt(const Fahrzeug& fahrzeug) const { return offenRappen(fahrzeug) == 0; }

  // Zusatzfeld "vehicle" für die Antwort an die Oberfläche.
  std::string fahrzeugFeld(const Fahrzeug& fahrzeug) const {
    return "\"vehicle\":" + fahrzeugJson(fahrzeug);
  }

  std::string fahrzeugJson(const Fahrzeug& fahrzeug) const {
    long minutenGeparkt = minuten(fahrzeug);
    return "{\"plate\":\"" + fahrzeug.kennzeichen + "\",\"entry\":\"" +
           zeitText(fahrzeug.einfahrtUnixzeit) + "\",\"minutes\":" +
           std::to_string(minutenGeparkt) + ",\"fee\":\"" + chf(feeRappen(minutenGeparkt)) + "\",\"paid\":" +
           (bezahlt(fahrzeug) ? "true" : "false") + ",\"paidAmount\":\"" +
           chf(fahrzeug.bezahltRappen) + "\",\"open\":\"" + chf(offenRappen(fahrzeug)) + "\"}";
  }

  Fahrzeugspeicher& speicher_;
  Uhr& uhr_;
  Log& log_;
};
