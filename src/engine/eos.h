// Vermittlung ueber Epic Online Services: anonyme Anmeldung, Lobby als Treffpunkt fuer den Code, Pakete ueber Epics Server.
// Ohne das SDK in third_party/eos wird eine leere Fassung gebaut, dann bleibt die direkte Verbindung.
#pragma once
#include <cstdint>
#include <string>

namespace eos {
enum State { Off, Busy, Ready, NotFound, Failed };
bool available();                                   // SDK eingebaut und DLL vorhanden
void host(const std::string& id);                   // Treffpunkt eroeffnen, danach state() abfragen
void join(const std::string& id);                   // Gastgeber suchen; bei Ready ist er Gegenstelle peer()
void stop();                                        // Treffpunkt schliessen, letzte Pakete gehen noch hinaus
void tick(double now);                              // jeden Frame, auch nach stop()
void quit(bool force = false);                      // beim Beenden des Programms
State state(); int peer(); const std::string& id(); // Der Name kann sich beim Eroeffnen aendern, falls er schon vergeben war
bool send(int peer, const void* d, size_t n, bool queue); int receive(void* d, size_t cap, int& peer); // Bytes oder -1
std::string newId();
extern void (*log)(const char*); extern bool testFresh, testFail; // Test: zwei Spieler auf einem Rechner brauchen zwei Kennungen
}
