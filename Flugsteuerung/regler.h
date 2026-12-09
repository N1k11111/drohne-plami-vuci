// =====================================================================
//  regler.h  -  unser PID-Regler
//
//  Ein PID-Regler bekommt einen Sollwert (was wir wollen) und einen
//  Istwert (was der Sensor misst) und rechnet aus, wie stark die
//  Motoren gegensteuern sollen.
//    P = reagiert auf den Fehler jetzt
//    I = zählt den Fehler über die Zeit zusammen (gegen dauerhaftes Abdriften)
//    D = reagiert darauf, wie schnell sich der Fehler ändert (bremst ab)
// =====================================================================
#pragma once

struct PID {
  float p, i, d;
  float iSumme;
  float letzterFehler;
};

// Wird einmal pro Durchlauf (250 Hz) aufgerufen.
// Weil die Zeit pro Durchlauf immer gleich ist (4 ms), stecken wir die
// Zeit einfach mit in die I- und D-Werte und rechnen nicht extra mit dt.
inline float pidBerechnen(PID &pid, float soll, float ist) {
  float fehler = soll - ist;

  // I-Anteil aufaddieren und begrenzen (sonst "läuft er weg")
  pid.iSumme += fehler * pid.i;
  pid.iSumme = constrain(pid.iSumme, -PID_I_MAX, PID_I_MAX);

  // D-Anteil: wie stark hat sich der Fehler seit dem letzten Mal geändert?
  float dAnteil = (fehler - pid.letzterFehler) * pid.d;
  pid.letzterFehler = fehler;

  float ausgabe = fehler * pid.p + pid.iSumme + dAnteil;
  return constrain(ausgabe, -PID_OUT_MAX, PID_OUT_MAX);
}

// Wenn die Drohne am Boden steht, muss der I-Anteil auf 0,
// sonst sammelt er Fehler und die Drohne kippt beim Abheben.
inline void pidZuruecksetzen(PID &pid) {
  pid.iSumme = 0;
  pid.letzterFehler = 0;
}
