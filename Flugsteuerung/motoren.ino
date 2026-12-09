// =====================================================================
//  motoren.ino  -  Pulse für die ESCs erzeugen
//
//  Ein ESC versteht Pulse wie ein Servo: 1000 µs = aus, 2000 µs = Vollgas.
//  Die normale Servo-Bibliothek schickt aber nur 50 Pulse pro Sekunde.
//  Für eine Drohne ist das zu langsam, wir wollen 250 pro Sekunde.
//  Darum machen wir die Pulse selbst:
//    1. alle 4 Pins gleichzeitig auf HIGH
//    2. Sensor lesen (die Zeit nutzen wir sinnvoll)
//    3. warten und jeden Pin genau nach seiner Pulslänge auf LOW
//
//  Wir schalten die Pins über PORTD statt mit digitalWrite(), weil das
//  viel schneller ist. PORTD ist ein Register, jedes Bit ist ein Pin:
//    Bit:  7  6  5  4  3  2  1  0
//    Pin: D7 D6 D5 D4 D3 D2 D1 D0
//  0b11110000 heißt also: D4, D5, D6 und D7.
// =====================================================================

#define MOTOR_PINS 0b11110000

unsigned long pulsStart;

void motorenStarten() {
  DDRD |= MOTOR_PINS;   // D4-D7 als Ausgang (DDRD = "Richtung" der Pins)
  PORTD &= ~MOTOR_PINS; // erst mal alle LOW
}

void pulseStarten() {
  pulsStart = micros();
  PORTD |= MOTOR_PINS;  // alle 4 Pins HIGH
}

// Wartet, bis alle Pulse fertig sind. Jeder Pin geht LOW, sobald
// seine Zeit (motor[0..3] in µs) vorbei ist.
void pulseBeenden() {
  while (PORTD & MOTOR_PINS) {
    unsigned long vergangen = micros() - pulsStart;
    if (vergangen >= (unsigned long)motor[0]) PORTD &= 0b11101111;  // D4 aus
    if (vergangen >= (unsigned long)motor[1]) PORTD &= 0b11011111;  // D5 aus
    if (vergangen >= (unsigned long)motor[2]) PORTD &= 0b10111111;  // D6 aus
    if (vergangen >= (unsigned long)motor[3]) PORTD &= 0b01111111;  // D7 aus
  }
}

// Für Wartezeiten (z.B. Kalibrieren): ein 1000-µs-Puls an alle Motoren
// und dann warten, bis 4 ms um sind. So bleiben die ESCs ruhig.
void motorAusPulsSenden() {
  unsigned long start = micros();
  PORTD |= MOTOR_PINS;
  while (micros() - start < MOTOR_AUS) {}
  PORTD &= ~MOTOR_PINS;
  while (micros() - start < LOOP_ZEIT_US) {}
}
