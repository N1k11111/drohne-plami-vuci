# Drohne Plami Vuci 🚁

Unser selbst gebauter Quadrocopter. Die komplette Flugregelung läuft auf einem
**Arduino Nano** und ist selbst programmiert (kein fertiger Flugcontroller).

## ⚠️ Sicherheit zuerst

- **Beim Testen am Tisch sind die Propeller IMMER ab.** Auch bei "nur kurz was ausprobieren".
- Propeller erst drauf, wenn alle Tests unten funktioniert haben.
- Beim ersten Flug: draußen, viel Platz, keine Leute in der Nähe, Drohne am besten
  mit einer Schnur am Boden festbinden (nur ein paar Zentimeter Spiel).
- LiPo nie tiefentladen (unter 3,5 V pro Zelle aufhören), nur mit dem Ladegerät
  im LiPo-Sack laden, aufgeblähte Akkus nicht mehr benutzen.
- Vor dem Anstecken vom LiPo: Gas ganz unten und Arm-Schalter aus.
- Die Drohne wiegt ca. 900 g, dafür braucht man in Österreich eine Registrierung
  bei Austro Control.

## Ordner

| Ordner | Was ist drin |
|---|---|
| `Flugsteuerung/` | Das eigentliche Flugprogramm (in der Arduino-IDE `Flugsteuerung.ino` öffnen, die anderen Dateien kommen als Tabs mit) |
| `tests/test_imu/` | Test 1: Sensor auslesen, Winkel und Richtungen prüfen |
| `tests/test_empfaenger/` | Test 2: Fernsteuerung auslesen |
| `tests/esc_kalibrierung/` | Test 3: ESCs einmal kalibrieren |
| `tests/test_motoren/` | Test 4: Jeden Motor einzeln laufen lassen, Drehrichtung prüfen |

Im Flugprogramm:

| Datei | Aufgabe |
|---|---|
| `Flugsteuerung.ino` | Hauptschleife, Arming, Motormischung |
| `einstellungen.h` | **Alle Werte zum Anpassen** (Pins, Kanäle, PID-Werte, Richtungen) |
| `regler.h` | PID-Regler |
| `imu.ino` | MPU6050 lesen, Winkel mit Komplementärfilter ausrechnen |
| `empfaenger.ino` | PPM-Signal vom Empfänger lesen, Failsafe-Erkennung |
| `motoren.ino` | 250-Hz-Pulse für die ESCs erzeugen |

Es werden keine extra Bibliotheken gebraucht. `Wire` und `Servo` sind schon in der
Arduino-IDE dabei. Board: **Arduino Nano**, Prozessor ATmega328P (bei manchen
Nachbauten "ATmega328P (Old Bootloader)" auswählen).

## Verkabelung

| Bauteil | Pin am Bauteil | Arduino Nano |
|---|---|---|
| MPU6050 (GY-521) | VCC | 5V |
| | GND | GND |
| | SDA | A4 |
| | SCL | A5 |
| Empfänger iA6B | PPM-Signal (Steckplatz CH1, Signal-Pin) | D2 |
| | + / − | 5V / GND (vom BEC eines ESC oder Nano) |
| ESC 1 (vorne rechts) | Signal (weiß/gelb) | D4 |
| ESC 2 (hinten rechts) | Signal | D5 |
| ESC 3 (hinten links) | Signal | D6 |
| ESC 4 (vorne links) | Signal | D7 |
| alle ESCs | GND (schwarz/braun) | GND |
| ein ESC | 5V-BEC (rot) | 5V (versorgt Nano + Empfänger im Flug) |

**Wichtig:** Nur von **einem** ESC das rote 5V-Kabel benutzen. Bei den anderen drei
das rote Kabel aus dem Stecker ziehen und isolieren, sonst arbeiten die BECs
gegeneinander. Wenn der Nano gleichzeitig am USB hängt, auch beim einen ESC das rote
Kabel abmachen (oder LiPo ab lassen), damit USB und BEC sich nicht stören.

Einbau vom Sensor: Chip nach **oben**, der **X-Pfeil** auf der Platine zeigt nach
**vorne**, möglichst genau in der Mitte vom Rahmen. Am besten auf ein Stück
Schaumstoff oder doppelseitiges Schaumklebeband kleben (gegen Vibrationen).

```
        vorne
   M4 (CW)    M1 (CCW)
   D7              D4
        [Arduino]
   D6              D5
   M3 (CCW)   M2 (CW)
        hinten
```

## Einstellungen am Sender (FlySky FS-i6X)

1. **PPM einschalten:** System → RX Setup → Output mode → PPM.
2. **Arm-Schalter:** Functions setup → Aux. channels → Channel 5 auf **SwA**.
3. **Failsafe:** Functions setup → Failsafe → für **jeden Kanal** einstellen,
   vor allem CH3 (Gas) auf ganz unten und CH5 (Schalter) auf aus. Dann geht die
   Drohne bei Signalverlust sicher aus, auch falls der Empfänger noch weiter Werte
   schickt. Unser Code schaltet zusätzlich ab, wenn 100 ms lang gar kein PPM kommt.

## Reihenfolge zum Testen

1. **test_imu** hochladen. Prüfen: rechte Seite runter → Roll positiv, Nase hoch →
   Nick positiv, Nase nach rechts drehen → GierRate positiv. Falls nicht, in
   `einstellungen.h` bei `SENSOR_ROLL` / `SENSOR_NICK` / `SENSOR_GIER` das Vorzeichen
   umdrehen.
2. **test_empfaenger** hochladen. Prüfen, dass alle Kanäle zwischen 1000 und 2000
   liegen und in die richtige Richtung gehen (Roll rechts = 2000, Nick vorne = 2000,
   Gas oben = 2000, Gier rechts = 2000). Sonst im Sender "Reverse" benutzen.
3. **esc_kalibrierung** – Propeller ab! Anleitung steht oben im Sketch.
4. **test_motoren** – Propeller ab! Reihenfolge und Drehrichtung prüfen.
5. **Flugsteuerung** hochladen, Propeller noch ab. Mit `DEBUG 1` in
   `einstellungen.h` kann man im Seriellen Monitor zuschauen. Drohne in der Hand
   kippen: die Motoren auf der Seite, die nach unten geht, müssen schneller werden.
   Danach `DEBUG` wieder auf 0!
6. Erst dann Propeller drauf (richtige Richtung!) und vorsichtig festgebunden testen.

## Bedienung

- Einschalten: LiPo anstecken, Drohne **gerade hinstellen und nicht bewegen**.
  Ca. 8 Sekunden lang blinkt die LED, da wird das Gyro kalibriert.
- **Scharf schalten:** Gas ganz unten, dann Schalter SwA an. Die LED leuchtet und die
  Motoren drehen langsam im Leerlauf. Scharf geht nur, wenn die Drohne gerade steht
  und der Schalter vorher einmal aus war.
- **Ausschalten:** Schalter SwA aus. Die Motoren gehen sofort aus.
- LED blinkt langsam = kein Signal von der Fernsteuerung (oder Sensorfehler).

## Wie die Regelung funktioniert (kurz)

1. Der MPU6050 misst Drehrate (Gyro) und Schwerkraft (Beschleunigung).
   Der **Komplementärfilter** mischt beides: 99,8 % Gyro + 0,2 % Beschleunigung.
   So bekommen wir einen Winkel, der schnell reagiert und trotzdem nicht wegdriftet.
2. Die Knüppel geben einen **Sollwinkel** vor (max. 30°). Das nennt man
   "Angle Mode", die Drohne richtet sich von selbst wieder gerade aus.
3. Aus dem Winkelfehler wird eine gewünschte Drehrate, und der **PID-Regler**
   rechnet aus, wie stark gegengesteuert wird (einer für Roll, Nick und Gier).
4. Die **Motormischung** verteilt Gas + Roll + Nick + Gier auf die 4 Motoren.
5. Das alles 250 Mal pro Sekunde (alle 4 ms).

## PID einstellen (Tuning)

Die PID-Werte in `einstellungen.h` sind nur Startwerte. So kann man vorgehen:

1. I und D für Roll/Nick erst mal auf 0, P klein (z.B. 0,5).
2. P langsam erhöhen, bis die Drohne anfängt schnell zu zittern/schwingen, dann
   wieder etwas runter (ca. 70 % davon).
3. D erhöhen, bis Schwingen nach einem Stups schnell aufhört. Zu viel D = Motoren
   werden heiß und klingen rau.
4. I erhöhen, bis die Drohne nicht mehr langsam in eine Richtung wegdriftet.
5. Immer nur einen Wert auf einmal ändern und aufschreiben, was passiert ist.

## Bekannte Grenzen

- Bei Signalverlust gehen die Motoren aus und die Drohne fällt runter. Ohne
  Höhensensor oder GPS können wir nicht sicher landen, also lieber aus als wegfliegen.
- Es gibt noch keine Akku-Überwachung. Am Sender einen Timer stellen (z.B. 4 Minuten)!
- Wenn der Sensor im Flug ausfällt, schaltet die Drohne auch ab. Danach muss man
  den Arduino neu starten.
