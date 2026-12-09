// =====================================================================
//  empfaenger.ino  -  PPM-Signal vom FlySky iA6B lesen
//
//  Bei PPM kommen alle Kanäle hintereinander über EIN Kabel.
//  Zwischen zwei steigenden Flanken liegt immer genau ein Kanal
//  (1000 bis 2000 µs). Nach dem letzten Kanal kommt eine lange Pause
//  (mehr als 3000 µs), daran erkennen wir, dass es wieder bei CH1 losgeht.
//
//    |_|‾‾‾‾|_|‾‾‾‾‾‾|_|‾‾‾|  ...  |_|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_|‾‾‾‾
//     <-CH1->  <-CH2->              <-- lange Pause --> CH1 ...
//
//  Das Messen macht ein Interrupt: Immer wenn an D2 das Signal von LOW
//  auf HIGH geht, unterbricht der Arduino kurz alles und ruft
//  ppmInterrupt() auf. So verpassen wir keinen Kanal.
// =====================================================================

// "volatile" heißt: der Wert kann sich jederzeit im Interrupt ändern
volatile uint16_t ppmWerte[ANZAHL_KANAELE];
volatile uint8_t ppmIndex = 0;
volatile unsigned long letzteFlanke = 0;
volatile unsigned long letztesPaketMs = 0;

void ppmInterrupt() {
  unsigned long jetzt = micros();
  unsigned long dauer = jetzt - letzteFlanke;
  letzteFlanke = jetzt;

  if (dauer > 3000) {
    // Lange Pause = neues Paket fängt an.
    // Nur wenn vorher genug Kanäle kamen, war das letzte Paket gültig.
    if (ppmIndex >= 5) letztesPaketMs = millis();
    ppmIndex = 0;
    return;
  }

  if (ppmIndex < ANZAHL_KANAELE) {
    // Nur sinnvolle Werte übernehmen (Störungen ignorieren)
    if (dauer >= 900 && dauer <= 2100) ppmWerte[ppmIndex] = dauer;
    ppmIndex++;
  }
}

void empfaengerStarten() {
  pinMode(PIN_PPM, INPUT);
  // Sichere Startwerte: Knüppel in der Mitte, Gas und Schalter unten
  for (int k = 0; k < ANZAHL_KANAELE; k++) {
    ppmWerte[k] = 1500;
    kanal[k] = 1500;
  }
  ppmWerte[KANAL_GAS] = 1000;
  ppmWerte[KANAL_ARM] = 1000;
  kanal[KANAL_GAS] = 1000;
  kanal[KANAL_ARM] = 1000;
  attachInterrupt(digitalPinToInterrupt(PIN_PPM), ppmInterrupt, RISING);
}

// Kopiert die Werte aus dem Interrupt in kanal[].
// Während dem Kopieren schalten wir Interrupts kurz aus, damit kein
// Wert halb alt und halb neu ist.
void empfaengerLesen() {
  noInterrupts();
  for (int k = 0; k < ANZAHL_KANAELE; k++) kanal[k] = ppmWerte[k];
  interrupts();
}

// true, wenn in den letzten FAILSAFE_ZEIT_MS ein gültiges Paket kam
bool signalOk() {
  noInterrupts();
  unsigned long letztes = letztesPaketMs;
  interrupts();
  if (letztes == 0) return false;  // noch nie ein Paket bekommen
  return millis() - letztes < FAILSAFE_ZEIT_MS;
}
