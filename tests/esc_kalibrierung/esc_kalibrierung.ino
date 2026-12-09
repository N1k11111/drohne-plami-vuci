// =====================================================================
//  Test 3: ESCs kalibrieren
//
//  Wozu? Jeder ESC muss lernen, welcher Puls "Gas aus" (1000 µs) und
//  welcher "Vollgas" (2000 µs) ist. Sonst laufen die 4 Motoren bei
//  gleichem Signal unterschiedlich schnell. Das macht man EINMAL.
//
//  !!! PROPELLER AB !!! Bei der Kalibrierung gibt der Code kurz Vollgas.
//
//  So geht's:
//    1. LiPo ist AB. Arduino nur über USB anschließen.
//    2. Hochladen, Seriellen Monitor auf 115200 Baud öffnen.
//    3. Das Programm schickt jetzt 2000 µs (Vollgas) an alle ESCs.
//    4. Jetzt den LiPo anstecken. Die ESCs piepsen (Melodie + 2 Pieps).
//    5. Im Seriellen Monitor irgendein Zeichen senden (z.B. "x" + Enter).
//    6. Das Programm schickt 1000 µs. Die ESCs piepsen zur Bestätigung.
//    7. Fertig! LiPo ab.
//  (Genaue Piepstöne stehen in der Anleitung von den ESCs, die sind
//   je nach Hersteller etwas anders.)
//
//  Hier benutzen wir die Servo-Bibliothek, weil 50 Hz zum Kalibrieren
//  völlig reichen und es einfacher ist.
// =====================================================================

#include <Servo.h>

Servo esc[4];
const int pins[4] = {4, 5, 6, 7};

void alleSetzen(int mikrosekunden) {
  for (int m = 0; m < 4; m++) esc[m].writeMicroseconds(mikrosekunden);
}

void setup() {
  Serial.begin(115200);
  for (int m = 0; m < 4; m++) esc[m].attach(pins[m], 1000, 2000);

  alleSetzen(2000);
  Serial.println(F("=== ESC-Kalibrierung ==="));
  Serial.println(F("SIND DIE PROPELLER AB?"));
  Serial.println(F("Sende jetzt 2000 us (Vollgas)."));
  Serial.println(F("-> Jetzt LiPo anstecken und auf die Pieptoene warten."));
  Serial.println(F("-> Dann ein Zeichen senden."));

  while (Serial.available() == 0) {}
  while (Serial.available() > 0) Serial.read();

  alleSetzen(1000);
  Serial.println(F("Sende 1000 us (aus). ESCs sollten bestaetigen."));
  Serial.println(F("Fertig! LiPo wieder abstecken."));
}

void loop() {
  alleSetzen(1000);  // sicherheitshalber immer "aus" schicken
}
