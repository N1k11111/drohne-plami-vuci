// =====================================================================
//  Test 1: MPU6050 auslesen und Winkel anzeigen
//
//  Wozu? Bevor die Motoren drankommen, wollen wir sicher sein, dass
//  der Sensor richtig verkabelt ist und die Richtungen stimmen.
//
//  So geht's:
//    1. Hochladen, Seriellen Monitor (oder Plotter) auf 115200 Baud
//    2. Drohne beim Start 2 Sekunden still halten (Kalibrierung)
//    3. Drohne kippen und schauen:
//         rechte Seite runter   -> Roll muss POSITIV werden
//         Nase hoch             -> Nick muss POSITIV werden
//         Nase nach rechts drehen -> GierRate muss POSITIV werden
//    Wenn etwas falsch herum ist: unten bei SENSOR_... 1 auf -1 ändern
//    und den gleichen Wert dann auch in Flugsteuerung/einstellungen.h
//    eintragen!
//
//  Verkabelung: VCC -> 5V, GND -> GND, SDA -> A4, SCL -> A5
// =====================================================================

#include <Wire.h>

#define SENSOR_ROLL 1
#define SENSOR_NICK 1
#define SENSOR_GIER 1

#define MPU_ADRESSE 0x68

int16_t ax, ay, az, gx, gy, gz;
float offX = 0, offY = 0, offZ = 0;
float roll = 0, nick = 0;
unsigned long letzteZeit;

void schreibeRegister(uint8_t reg, uint8_t wert) {
  Wire.beginTransmission(MPU_ADRESSE);
  Wire.write(reg);
  Wire.write(wert);
  Wire.endTransmission();
}

void lesen() {
  Wire.beginTransmission(MPU_ADRESSE);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADRESSE, 14);
  ax = Wire.read() << 8 | Wire.read();
  ay = Wire.read() << 8 | Wire.read();
  az = Wire.read() << 8 | Wire.read();
  Wire.read(); Wire.read();
  gx = Wire.read() << 8 | Wire.read();
  gy = Wire.read() << 8 | Wire.read();
  gz = Wire.read() << 8 | Wire.read();
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);

  Wire.beginTransmission(MPU_ADRESSE);
  if (Wire.endTransmission() != 0) {
    Serial.println(F("MPU6050 nicht gefunden! Kabel an A4/A5 pruefen."));
    while (true) {}
  }

  schreibeRegister(0x6B, 0x00);
  schreibeRegister(0x1B, 0x08);
  schreibeRegister(0x1C, 0x10);
  schreibeRegister(0x1A, 0x03);

  Serial.println(F("Kalibriere Gyro, nicht bewegen..."));
  long sx = 0, sy = 0, sz = 0;
  for (int n = 0; n < 500; n++) {
    lesen();
    sx += gx; sy += gy; sz += gz;
    delay(4);
  }
  offX = sx / 500.0; offY = sy / 500.0; offZ = sz / 500.0;

  lesen();
  roll = atan2((float)ay * SENSOR_ROLL, az) * 57.3;
  nick = atan2((float)ax * SENSOR_NICK, sqrt((float)ay * ay + (float)az * az)) * 57.3;
  letzteZeit = micros();
}

void loop() {
  // genau wie in der Flugsteuerung: 250 Mal pro Sekunde
  while (micros() - letzteZeit < 4000) {}
  letzteZeit = micros();
  lesen();

  float rRoll =  (gx - offX) / 65.5 * SENSOR_ROLL;
  float rNick = -(gy - offY) / 65.5 * SENSOR_NICK;
  float rGier = -(gz - offZ) / 65.5 * SENSOR_GIER;

  float fax = ax, fay = ay, faz = az;
  float accRoll = atan2(fay * SENSOR_ROLL, faz) * 57.3;
  float accNick = atan2(fax * SENSOR_NICK, sqrt(fay * fay + faz * faz)) * 57.3;

  roll = (roll + rRoll * 0.004) * 0.998 + accRoll * 0.002;
  nick = (nick + rNick * 0.004) * 0.998 + accNick * 0.002;

  // 10 Mal pro Sekunde ausgeben. Format passt auch für den Seriellen Plotter.
  static int z = 0;
  if (++z >= 25) {
    z = 0;
    Serial.print(F("Roll:"));      Serial.print(roll, 1);
    Serial.print(F(" Nick:"));     Serial.print(nick, 1);
    Serial.print(F(" GierRate:")); Serial.print(rGier, 1);
    Serial.print(F(" AccRoll:"));  Serial.print(accRoll, 1);
    Serial.print(F(" AccNick:"));  Serial.println(accNick, 1);
  }
}
