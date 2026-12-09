// =====================================================================
//  Flugsteuerung für unseren Quadrocopter "Plami Vuci"
//
//  Hardware: Arduino Nano, MPU6050, 4x 30A-ESC (SimonK), 920KV-Motoren,
//            FlySky FS-i6X mit Empfänger iA6B (PPM), 3S-LiPo
//
//  Was das Programm macht (250 Mal pro Sekunde):
//    1. Knüppel von der Fernsteuerung lesen
//    2. prüfen, ob die Drohne scharf geschaltet ist (Arming)
//    3. aus den Knüppeln ausrechnen, wie schräg die Drohne sein soll
//    4. mit dem PID-Regler ausrechnen, wie stark gegengesteuert wird
//    5. das auf die 4 Motoren verteilen (Motormischung)
//    6. Pulse an die ESCs schicken und dabei den Sensor lesen
//
//  Die anderen Dateien in diesem Ordner (Tabs in der Arduino-IDE):
//    einstellungen.h  -> alle Werte zum Anpassen
//    regler.h         -> PID-Regler
//    imu.ino          -> Sensor lesen + Winkel ausrechnen
//    empfaenger.ino   -> PPM-Signal vom Empfänger lesen
//    motoren.ino      -> Pulse für die ESCs erzeugen
//
//  !!! ACHTUNG: Beim Testen am Tisch IMMER die Propeller abmachen !!!
// =====================================================================

#include <Wire.h>
#include "einstellungen.h"
#include "regler.h"

// ----- Werte, die in mehreren Dateien gebraucht werden -----

// Vom Sensor (imu.ino rechnet sie aus)
float winkelRoll = 0, winkelNick = 0;            // in Grad
float rateRoll = 0, rateNick = 0, rateGier = 0;  // in Grad pro Sekunde
bool imuFehler = false;

// Von der Fernsteuerung (empfaenger.ino), Werte 1000..2000 µs
int kanal[ANZAHL_KANAELE];

// Pulslänge für jeden Motor in µs (motoren.ino schickt sie raus)
int motor[4] = {MOTOR_AUS, MOTOR_AUS, MOTOR_AUS, MOTOR_AUS};

// Ist die Drohne scharf (Motoren dürfen drehen)?
bool scharf = false;
// Damit man nicht aus Versehen scharf schaltet: der Schalter muss
// erst einmal AUS gewesen sein, bevor man scharf schalten kann.
bool armSchalterWarAus = false;

// Drei PID-Regler (p, i, d, iSumme, letzterFehler)
PID pidRoll = {PID_ROLL_P, PID_ROLL_I, PID_ROLL_D, 0, 0};
PID pidNick = {PID_NICK_P, PID_NICK_I, PID_NICK_D, 0, 0};
PID pidGier = {PID_GIER_P, PID_GIER_I, PID_GIER_D, 0, 0};

unsigned long loopTimer;

// =====================================================================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);  // LED an = wir starten gerade

  motorenStarten();   // Pins D4-D7 als Ausgang, alle Motoren auf AUS
  empfaengerStarten();
  imuStarten();

  if (!imuVorhanden()) {
    // Ohne Sensor kann die Drohne nicht fliegen -> für immer hier bleiben
    Serial.println(F("FEHLER: MPU6050 nicht gefunden! Verkabelung pruefen."));
    while (true) {
      motorAusPulsSenden();
      digitalWrite(PIN_LED, (millis() / 100) % 2);  // schnell blinken
    }
  }

  // Gyro-Nullpunkt messen. Drohne dabei NICHT bewegen!
  Serial.println(F("Gyro wird kalibriert, Drohne nicht bewegen..."));
  gyroKalibrieren();
  Serial.println(F("Fertig. Zum Scharfschalten: Gas ganz unten, Schalter CH5 an."));

  digitalWrite(PIN_LED, LOW);
  loopTimer = micros();
}

// =====================================================================
void loop() {
  // ---- 1. Fernsteuerung lesen ----
  empfaengerLesen();          // schreibt die Werte in kanal[]
  bool signalDa = signalOk(); // kam in den letzten 100 ms ein Paket?

  // ---- 2. Arming / Disarming / Failsafe ----
  armingPruefen(signalDa);

  // ---- 3. Sollwerte aus den Knüppeln ----
  // knueppel() macht aus 1000..2000 eine Zahl von -1 bis +1
  float sollWinkelRoll = knueppel(kanal[KANAL_ROLL]) * MAX_WINKEL * RICHTUNG_ROLL;
  float sollWinkelNick = knueppel(kanal[KANAL_NICK]) * MAX_WINKEL * RICHTUNG_NICK;
  float sollRateGier   = knueppel(kanal[KANAL_GIER]) * MAX_GIER_RATE * RICHTUNG_GIER;

  // Knüppel nach vorne = Nase runter = negativer Nickwinkel
  sollWinkelNick = -sollWinkelNick;

  // Aus dem Winkelfehler wird eine gewünschte Drehrate.
  // Beispiel: Drohne ist 10° zu weit rechts -> sie soll mit 40°/s zurückdrehen
  float sollRateRoll = WINKEL_P * (sollWinkelRoll - winkelRoll);
  float sollRateNick = WINKEL_P * (sollWinkelNick - winkelNick);

  // ---- 4. + 5. PID und Motormischung ----
  int gas = constrain(kanal[KANAL_GAS], MOTOR_AUS, GAS_MAX);

  if (scharf) {
    float roll = pidBerechnen(pidRoll, sollRateRoll, rateRoll);
    float nick = pidBerechnen(pidNick, sollRateNick, rateNick);
    float gier = pidBerechnen(pidGier, sollRateGier, rateGier);

    // Am Boden mit wenig Gas: I-Anteil nicht aufsammeln lassen
    if (gas < 1150) {
      pidZuruecksetzen(pidRoll);
      pidZuruecksetzen(pidNick);
      pidZuruecksetzen(pidGier);
    }

    motorenMischen(gas, roll, nick, gier);
  } else {
    pidZuruecksetzen(pidRoll);
    pidZuruecksetzen(pidNick);
    pidZuruecksetzen(pidGier);
    for (int m = 0; m < 4; m++) motor[m] = MOTOR_AUS;
  }

  ledAnzeigen(signalDa);

#if DEBUG
  debugAusgabe();
#endif

  // ---- 6. Warten bis 4 ms um sind, dann Pulse + Sensor ----
  while (micros() - loopTimer < LOOP_ZEIT_US) {
    // warten, damit jeder Durchlauf genau gleich lang ist
  }
  loopTimer = micros();

  pulseStarten();     // alle 4 Motor-Pins auf HIGH
  imuLesen();         // dauert ca. 0,4 ms, passiert während die Pulse laufen
  pulseBeenden();     // jeden Pin nach seiner Zeit wieder auf LOW
  winkelBerechnen();  // neue Winkel für den nächsten Durchlauf
}

// =====================================================================
//  Motormischung für X-Rahmen
//
//        vorne
//    M4(CW)   M1(CCW)
//         \   /     .
//           X       .
//         /   \     .
//    M3(CCW)  M2(CW)
//        hinten
//  (die Punkte rechts sind nur da, weil ein "\" am Zeilenende
//   in C++ die nächste Zeile mit in den Kommentar zieht)
//
//  Roll nach rechts  -> linke Motoren schneller, rechte langsamer
//  Nase hoch         -> vordere Motoren schneller, hintere langsamer
//  Drehen nach rechts (im Uhrzeigersinn) -> die CCW-Motoren schneller.
//  Grund: ein Propeller drückt den Rahmen immer andersrum, als er selbst
//  dreht. CCW-Propeller drehen also den Rahmen im Uhrzeigersinn.
// =====================================================================
void motorenMischen(int gas, float roll, float nick, float gier) {
  motor[0] = gas - roll + nick + gier;  // M1 vorne rechts  (CCW)
  motor[1] = gas - roll - nick - gier;  // M2 hinten rechts (CW)
  motor[2] = gas + roll - nick + gier;  // M3 hinten links  (CCW)
  motor[3] = gas + roll + nick - gier;  // M4 vorne links   (CW)

  // Kein Motor darf ausgehen (sonst kippt sie) oder über 2000 gehen
  for (int m = 0; m < 4; m++) {
    motor[m] = constrain(motor[m], MOTOR_LEERLAUF, MOTOR_MAX);
  }
}

// =====================================================================
//  Arming = Scharfschalten
//  Scharf geht nur, wenn: Signal da, Sensor ok, Gas ganz unten,
//  Schalter war vorher aus und Drohne steht ungefähr gerade.
//  Bei Signalverlust oder Sensorfehler -> sofort aus (Failsafe).
// =====================================================================
void armingPruefen(bool signalDa) {
  if (!signalDa || imuFehler) {
    // FAILSAFE: Motoren aus. Die Drohne fällt dann runter, aber das ist
    // immer noch besser, als wenn sie unkontrolliert wegfliegt.
    scharf = false;
    armSchalterWarAus = false;  // erst Schalter aus, dann wieder an
    return;
  }

  int schalter = kanal[KANAL_ARM];
  int gas = kanal[KANAL_GAS];

  if (schalter < 1300) {
    armSchalterWarAus = true;
    scharf = false;  // Disarming
  }

  bool gerade = abs(winkelRoll) < ARM_MAX_SCHRAEG && abs(winkelNick) < ARM_MAX_SCHRAEG;

  if (!scharf && armSchalterWarAus && schalter > 1700 && gas < 1050 && gerade) {
    scharf = true;
    pidZuruecksetzen(pidRoll);
    pidZuruecksetzen(pidNick);
    pidZuruecksetzen(pidGier);
  }
}

// Macht aus einem Kanalwert (1000..2000) eine Zahl von -1.0 bis +1.0
float knueppel(int wert) {
  int abweichung = wert - 1500;
  if (abs(abweichung) < TOTZONE) return 0;  // Totzone in der Mitte
  return constrain(abweichung / 500.0, -1.0, 1.0);
}

// LED: an = scharf, langsam blinken = kein Signal, aus = bereit
void ledAnzeigen(bool signalDa) {
  if (scharf) {
    digitalWrite(PIN_LED, HIGH);
  } else if (!signalDa || imuFehler) {
    digitalWrite(PIN_LED, (millis() / 250) % 2);
  } else {
    digitalWrite(PIN_LED, LOW);
  }
}

#if DEBUG
// Nur jedes 25. Mal ausgeben (10 Mal pro Sekunde), sonst wird es zu langsam
void debugAusgabe() {
  static int zaehler = 0;
  if (++zaehler < 25) return;
  zaehler = 0;
  Serial.print(F("Roll ")); Serial.print(winkelRoll, 1);
  Serial.print(F(" Nick ")); Serial.print(winkelNick, 1);
  Serial.print(F(" Gas ")); Serial.print(kanal[KANAL_GAS]);
  Serial.print(F(" scharf ")); Serial.print(scharf);
  Serial.print(F(" M "));
  for (int m = 0; m < 4; m++) { Serial.print(motor[m]); Serial.print(' '); }
  Serial.println();
}
#endif
