// =====================================================================
//  einstellungen.h
//  Hier stehen alle Werte, die man an unserer Drohne anpassen kann.
//  Wenn man etwas ändern will (PID-Werte, Kanäle, Richtungen),
//  muss man nur in dieser Datei schauen.
// =====================================================================
#pragma once

// ---------------------------------------------------------------------
//  Pins am Arduino Nano
// ---------------------------------------------------------------------
// PPM-Signal vom Empfänger (FlySky iA6B). D2 ist ein Interrupt-Pin,
// deshalb muss es genau dieser Pin sein.
#define PIN_PPM 2
// Eingebaute LED: an = Drohne ist scharf, blinkt = kein Signal / Fehler
#define PIN_LED 13
// Die Motoren hängen an D4, D5, D6 und D7. Das ist fest im Code
// (motoren.ino), weil wir die Pins direkt über PORTD schalten.
//   M1 = D4 = vorne rechts  (dreht gegen den Uhrzeigersinn, CCW)
//   M2 = D5 = hinten rechts (dreht im Uhrzeigersinn, CW)
//   M3 = D6 = hinten links  (dreht gegen den Uhrzeigersinn, CCW)
//   M4 = D7 = vorne links   (dreht im Uhrzeigersinn, CW)

// ---------------------------------------------------------------------
//  Empfänger / Fernsteuerung
// ---------------------------------------------------------------------
#define ANZAHL_KANAELE 8
// Welcher Kanal ist was? (beim FlySky FS-i6X ist das Standard so)
// Achtung: im Code fangen wir bei 0 an zu zählen, also CH1 = 0.
#define KANAL_ROLL 0   // CH1 = rechter Knüppel links/rechts
#define KANAL_NICK 1   // CH2 = rechter Knüppel vor/zurück
#define KANAL_GAS  2   // CH3 = linker Knüppel hoch/runter
#define KANAL_GIER 3   // CH4 = linker Knüppel links/rechts
#define KANAL_ARM  4   // CH5 = Schalter (im Sender auf SwA legen)

// Wenn so lange kein neues PPM-Paket kommt, gilt das Signal als weg
#define FAILSAFE_ZEIT_MS 100

// Falls ein Knüppel falsch herum wirkt: hier 1 auf -1 ändern
// (oder im Sender bei "Reverse" umstellen, das geht auch)
#define RICHTUNG_ROLL  1
#define RICHTUNG_NICK  1
#define RICHTUNG_GIER  1

// Totzone in der Knüppelmitte (in µs), damit die Drohne nicht
// wegdriftet, nur weil der Knüppel nicht genau auf 1500 steht
#define TOTZONE 8

// ---------------------------------------------------------------------
//  Sensor (MPU6050)
// ---------------------------------------------------------------------
// Der Sensor soll so eingebaut sein: Chip nach oben, der X-Pfeil auf
// der Platine zeigt nach VORNE. Mit dem Sketch tests/test_imu prüfen:
//   rechte Seite runter  -> Roll wird positiv
//   Nase hoch            -> Nick wird positiv
//   Nase nach rechts drehen -> Gier-Rate wird positiv
// Wenn etwas falsch herum ist: hier 1 auf -1 ändern.
#define SENSOR_ROLL  1
#define SENSOR_NICK  1
#define SENSOR_GIER  1

// Komplementärfilter: wie viel wir dem Gyro glauben (Rest = Beschleunigung)
// 0.998 heißt: 99,8 % Gyro, 0,2 % Beschleunigungssensor pro Durchlauf
#define FILTER_GYRO_ANTEIL 0.998

// ---------------------------------------------------------------------
//  Regelschleife
// ---------------------------------------------------------------------
// 4000 µs = 250 Mal pro Sekunde. Das schaffen die SimonK-ESCs locker.
#define LOOP_ZEIT_US 4000

// ---------------------------------------------------------------------
//  Motoren
// ---------------------------------------------------------------------
#define MOTOR_AUS     1000  // Puls für "Motor steht"
#define MOTOR_LEERLAUF 1100 // wenn scharf, drehen die Motoren langsam
#define MOTOR_MAX     2000
#define GAS_MAX       1800  // mehr Gas lassen wir nicht zu, damit die
                            // Regelung noch Luft nach oben hat

// ---------------------------------------------------------------------
//  Wie stark die Drohne auf die Knüppel reagiert
// ---------------------------------------------------------------------
#define MAX_WINKEL     30.0  // Grad, so weit kippt sie bei Vollausschlag
#define MAX_GIER_RATE 150.0  // Grad pro Sekunde beim Drehen
#define WINKEL_P        4.0  // Winkelfehler -> gewünschte Drehrate

// Arming nur, wenn die Drohne halbwegs gerade steht (Grad)
#define ARM_MAX_SCHRAEG 20.0

// ---------------------------------------------------------------------
//  PID-Werte (Startwerte, müssen noch eingestellt werden!)
//  Die Werte sind ungefähr die, mit denen viele Arduino-Quadrocopter
//  mit 250 Hz anfangen. Wie man sie einstellt, steht in der README.
// ---------------------------------------------------------------------
#define PID_ROLL_P 1.3
#define PID_ROLL_I 0.04
#define PID_ROLL_D 18.0

// Nick ist beim symmetrischen Rahmen gleich wie Roll
#define PID_NICK_P PID_ROLL_P
#define PID_NICK_I PID_ROLL_I
#define PID_NICK_D PID_ROLL_D

#define PID_GIER_P 4.0
#define PID_GIER_I 0.02
#define PID_GIER_D 0.0

#define PID_I_MAX   400.0  // so groß darf der I-Anteil höchstens werden
#define PID_OUT_MAX 400.0  // so groß darf die ganze PID-Ausgabe werden

// Zum Testen am PC auf 1 stellen. Beim Fliegen auf 0 lassen,
// weil Serial.print die Regelschleife langsamer macht!
#define DEBUG 0
