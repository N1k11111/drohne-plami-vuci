// =====================================================================
//  Test 2: Empfänger (FlySky iA6B, PPM) auslesen
//
//  So geht's:
//    1. Im Sender FS-i6X einstellen: System -> RX Setup -> Output mode
//       -> PPM. Und bei Aux. channels Kanal 5 auf SwA legen.
//    2. Hochladen, Seriellen Monitor auf 115200 Baud
//    3. Knüppel bewegen. Erwartet:
//         CH1 Roll: links ~1000, Mitte ~1500, rechts ~2000
//         CH2 Nick: zurück ~1000, vorne ~2000
//         CH3 Gas:  unten ~1000, oben ~2000
//         CH4 Gier: links ~1000, rechts ~2000
//         CH5 Schalter SwA: aus ~1000, an ~2000
//    Wenn ein Kanal andersrum ist: im Sender "Reverse" umstellen.
//    4. Sender ausschalten -> nach kurzer Zeit muss "KEIN SIGNAL" kommen
//       (oder die Failsafe-Werte, wenn man sie im Sender eingestellt hat)
//
//  Verkabelung: iA6B Kanal-1-Signal (PPM) -> D2, + -> 5V, - -> GND
// =====================================================================

#define PIN_PPM 2
#define ANZAHL_KANAELE 8

volatile uint16_t werte[ANZAHL_KANAELE];
volatile uint8_t ppmIndex = 0;
volatile unsigned long letzteFlanke = 0;
volatile unsigned long letztesPaketMs = 0;

void ppmInterrupt() {
  unsigned long jetzt = micros();
  unsigned long dauer = jetzt - letzteFlanke;
  letzteFlanke = jetzt;
  if (dauer > 3000) {
    if (ppmIndex >= 5) letztesPaketMs = millis();
    ppmIndex = 0;
    return;
  }
  if (ppmIndex < ANZAHL_KANAELE) {
    werte[ppmIndex] = dauer;
    ppmIndex++;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PPM, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_PPM), ppmInterrupt, RISING);
  Serial.println(F("Empfaenger-Test gestartet"));
}

void loop() {
  uint16_t kopie[ANZAHL_KANAELE];
  noInterrupts();
  for (int k = 0; k < ANZAHL_KANAELE; k++) kopie[k] = werte[k];
  unsigned long paket = letztesPaketMs;
  interrupts();

  if (paket == 0 || millis() - paket > 100) {
    Serial.println(F("KEIN SIGNAL"));
  } else {
    for (int k = 0; k < ANZAHL_KANAELE; k++) {
      Serial.print(F("CH"));
      Serial.print(k + 1);
      Serial.print(':');
      Serial.print(kopie[k]);
      Serial.print(F("  "));
    }
    Serial.println();
  }
  delay(100);
}
