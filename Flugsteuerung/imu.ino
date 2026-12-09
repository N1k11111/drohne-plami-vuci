// =====================================================================
//  imu.ino  -  MPU6050 lesen und Winkel ausrechnen
//
//  Der MPU6050 hat zwei Sensoren:
//    Gyroskop          -> misst, wie schnell sich die Drohne dreht (°/s)
//    Beschleunigung    -> misst, wo "unten" ist (Schwerkraft)
//  Das Gyro ist schnell und genau, driftet aber langsam weg.
//  Der Beschleunigungssensor driftet nicht, wackelt aber durch die
//  Vibrationen der Motoren. Darum mischen wir beide zusammen
//  (Komplementärfilter).
//
//  Wir benutzen keine Bibliothek, sondern lesen die Register direkt
//  über I2C (Wire). So sieht man genau, was passiert.
// =====================================================================

#define MPU_ADRESSE 0x68

// Umrechnung von Rohwert in echte Einheiten (steht im Datenblatt)
#define GYRO_LSB_PRO_GRAD 65.5  // bei Messbereich ±500 °/s
#define RAD_ZU_GRAD 57.29578

int16_t rohAccX, rohAccY, rohAccZ;
int16_t rohGyroX, rohGyroY, rohGyroZ;
float gyroOffsetX = 0, gyroOffsetY = 0, gyroOffsetZ = 0;
bool ersteMessung = true;

void schreibeRegister(uint8_t reg, uint8_t wert) {
  Wire.beginTransmission(MPU_ADRESSE);
  Wire.write(reg);
  Wire.write(wert);
  Wire.endTransmission();
}

void imuStarten() {
  Wire.begin();
  Wire.setClock(400000);  // schnelles I2C (400 kHz)
  // Falls das Kabel wackelt, soll der Arduino nicht für immer hängen
  // bleiben, sondern nach 3 ms abbrechen.
  Wire.setWireTimeout(3000, true);

  schreibeRegister(0x6B, 0x00);  // Sensor aufwecken (ist sonst im Schlafmodus)
  schreibeRegister(0x1B, 0x08);  // Gyro: Messbereich ±500 °/s
  schreibeRegister(0x1C, 0x10);  // Beschleunigung: Messbereich ±8 g
  schreibeRegister(0x1A, 0x03);  // eingebauter Tiefpass ca. 43 Hz gegen Vibrationen
}

bool imuVorhanden() {
  Wire.beginTransmission(MPU_ADRESSE);
  return Wire.endTransmission() == 0;
}

// Liest alle 14 Bytes auf einmal: Acc X/Y/Z, Temperatur, Gyro X/Y/Z
void imuLesen() {
  Wire.beginTransmission(MPU_ADRESSE);
  Wire.write(0x3B);  // ab diesem Register fangen die Messwerte an
  Wire.endTransmission(false);

  if (Wire.requestFrom(MPU_ADRESSE, 14) != 14) {
    imuFehler = true;  // Sensor antwortet nicht -> Failsafe
    return;
  }

  // Jeder Wert besteht aus 2 Bytes (zuerst das hohe Byte)
  rohAccX  = Wire.read() << 8 | Wire.read();
  rohAccY  = Wire.read() << 8 | Wire.read();
  rohAccZ  = Wire.read() << 8 | Wire.read();
  Wire.read(); Wire.read();  // Temperatur brauchen wir nicht
  rohGyroX = Wire.read() << 8 | Wire.read();
  rohGyroY = Wire.read() << 8 | Wire.read();
  rohGyroZ = Wire.read() << 8 | Wire.read();
}

// Das Gyro zeigt im Stillstand nie genau 0 an. Darum messen wir beim
// Start 2000 Mal und merken uns den Durchschnitt (Offset).
// Dauert ca. 8 Sekunden. Die Drohne darf sich dabei NICHT bewegen!
void gyroKalibrieren() {
  long summeX = 0, summeY = 0, summeZ = 0;
  const int anzahl = 2000;

  for (int n = 0; n < anzahl; n++) {
    imuLesen();
    summeX += rohGyroX;
    summeY += rohGyroY;
    summeZ += rohGyroZ;
    // Die ESCs wollen auch beim Warten Pulse bekommen, sonst piepsen sie
    motorAusPulsSenden();
    digitalWrite(PIN_LED, (n / 50) % 2);  // LED blinkt beim Kalibrieren
  }

  gyroOffsetX = (float)summeX / anzahl;
  gyroOffsetY = (float)summeY / anzahl;
  gyroOffsetZ = (float)summeZ / anzahl;
}

void winkelBerechnen() {
  // --- Drehraten in Grad pro Sekunde ---
  // Vorzeichen so, dass gilt: rechts runter = Roll +, Nase hoch = Nick +,
  // im Uhrzeigersinn drehen = Gier +  (siehe einstellungen.h)
  rateRoll =  (rohGyroX - gyroOffsetX) / GYRO_LSB_PRO_GRAD * SENSOR_ROLL;
  rateNick = -(rohGyroY - gyroOffsetY) / GYRO_LSB_PRO_GRAD * SENSOR_NICK;
  rateGier = -(rohGyroZ - gyroOffsetZ) / GYRO_LSB_PRO_GRAD * SENSOR_GIER;

  // --- Winkel aus dem Beschleunigungssensor ---
  float ax = rohAccX, ay = rohAccY, az = rohAccZ;  // als float, sonst Überlauf
  float accRoll = atan2(ay * SENSOR_ROLL, az) * RAD_ZU_GRAD;
  float accNick = atan2(ax * SENSOR_NICK, sqrt(ay * ay + az * az)) * RAD_ZU_GRAD;

  if (ersteMessung) {
    // Beim allerersten Mal nehmen wir einfach den Beschleunigungswinkel
    winkelRoll = accRoll;
    winkelNick = accNick;
    ersteMessung = false;
    return;
  }

  // --- Gyro aufaddieren (integrieren) ---
  float dt = LOOP_ZEIT_US / 1000000.0;  // 0,004 s
  winkelRoll += rateRoll * dt;
  winkelNick += rateNick * dt;

  // --- Komplementärfilter ---
  // Den Beschleunigungssensor nur benutzen, wenn er ungefähr 1 g misst.
  // Wenn die Drohne gerade stark beschleunigt, stimmt sein Winkel nicht.
  // Bei ±8 g sind 4096 Rohwerte = 1 g.
  float g = sqrt(ax * ax + ay * ay + az * az) / 4096.0;
  if (g > 0.8 && g < 1.2) {
    winkelRoll = winkelRoll * FILTER_GYRO_ANTEIL + accRoll * (1.0 - FILTER_GYRO_ANTEIL);
    winkelNick = winkelNick * FILTER_GYRO_ANTEIL + accNick * (1.0 - FILTER_GYRO_ANTEIL);
  }
}
