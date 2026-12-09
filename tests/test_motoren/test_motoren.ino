// =====================================================================
//  Test 4: Jeden Motor einzeln testen (Drehrichtung + Reihenfolge)
//
//  !!! PROPELLER AB !!!
//
//  So geht's:
//    1. ESCs vorher kalibrieren (Test 3).
//    2. Hochladen, Seriellen Monitor auf 115200 Baud, LiPo anstecken.
//    3. Eine Zahl 1 bis 4 senden -> dieser Motor dreht 3 Sekunden langsam.
//    4. Prüfen, ob es der richtige Motor ist und ob er richtig dreht
//       (von oben gesehen):
//         1 = vorne rechts  -> gegen den Uhrzeigersinn (CCW)
//         2 = hinten rechts -> im Uhrzeigersinn (CW)
//         3 = hinten links  -> gegen den Uhrzeigersinn (CCW)
//         4 = vorne links   -> im Uhrzeigersinn (CW)
//       Tipp: ein Stück Klebeband an die Motorglocke kleben, dann sieht
//       man die Richtung besser.
//    5. Dreht ein Motor falsch: zwei der drei Kabel zwischen ESC und
//       Motor vertauschen (egal welche zwei).
//    Senden von "0" stoppt alles sofort.
// =====================================================================

#include <Servo.h>

#define TEST_GAS 1150  // langsam, reicht zum Schauen

Servo esc[4];
const int pins[4] = {4, 5, 6, 7};
const char *namen[4] = {"vorne rechts (CCW)", "hinten rechts (CW)",
                        "hinten links (CCW)", "vorne links (CW)"};

void alleAus() {
  for (int m = 0; m < 4; m++) esc[m].writeMicroseconds(1000);
}

void setup() {
  Serial.begin(115200);
  for (int m = 0; m < 4; m++) esc[m].attach(pins[m], 1000, 2000);
  alleAus();
  Serial.println(F("Motortest. PROPELLER AB! Sende 1-4 fuer einen Motor, 0 = Stopp."));
}

void loop() {
  if (Serial.available() == 0) return;
  char c = Serial.read();

  if (c == '0') {
    alleAus();
    Serial.println(F("Stopp."));
  } else if (c >= '1' && c <= '4') {
    int m = c - '1';
    Serial.print(F("Motor "));
    Serial.print(m + 1);
    Serial.print(F(" = "));
    Serial.println(namen[m]);

    esc[m].writeMicroseconds(TEST_GAS);
    unsigned long start = millis();
    while (millis() - start < 3000) {
      // Not-Aus: wenn "0" kommt, sofort stoppen
      if (Serial.available() && Serial.read() == '0') break;
    }
    alleAus();
    Serial.println(F("aus."));
  }
}
