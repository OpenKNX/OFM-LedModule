# Changes

## Unveröffentlicht (nach 0.13.0)

### Dimmen und Farbe

- Behoben: RGB-, RGBW- und RGBTW-Farbszenen setzten eine Helligkeit nahe 0. Szenen mit Farbton und Sättigung werden
  richtig skaliert und lesen das richtige Byte.
- Relatives Dimmen läuft mit gleichmäßiger Geschwindigkeit und beachtet die Schrittweite (DPT 3.007). Wiederholte
  Telegramme erreichen Minimum und Maximum, der Status bleibt nicht mehr bei 1 % oder 99 % stehen.
- Der Helligkeitsstatus wird auf ganze Prozent gerundet statt abgeschnitten und meldet nie 0 %, solange das Licht an ist.
- Während eines Dimmvorgangs kommt der erste Zwischenwert des Status erst nach dem 1,5-fachen der Sendeverzögerung. Bei
  der Standard-Dimmzeit von 1 s wurde sonst manchmal kurz vor dem Endwert ein fast gleicher Zwischenwert gesendet.
- Relatives Dimmen der Farbtemperatur bei TW läuft mit gleichmäßiger Geschwindigkeit und beachtet die Schrittweite.
- Neu: relatives Dimmen der Farbtemperatur bei RGB, RGBW und RGBTW. Bisher sprang die Farbtemperatur auf den Endwert,
  Stopp wirkte nicht.
- Eine absolute Farbtemperatur bei RGB, RGBW und RGBTW schaltet das Licht nicht mehr ein und unterbricht keinen
  laufenden Helligkeitsübergang.
- Behoben: Szenen über das Zentralobjekt kamen bei den zugeordneten Kanälen nicht an.
- Der Farbtemperaturstatus bei RGB, RGBW und RGBTW wird etwa 15-mal schneller berechnet, während eines Übergangs seltener
  gesendet und hängt nicht mehr von der Helligkeit ab.
- Behoben: Überlauf des Blauanteils bei der Umrechnung der Farbtemperatur zwischen etwa 6500 und 6800 K.

### Netzteil-Relais

- „Ein“ wird je Leistungsanforderung höchstens dreimal angefordert statt jede Sekunde, bis ein Status kommt.
- „Aus“ wird nur noch einmal gesendet statt wiederholt, solange der Status „Ein“ bleibt.
- Ob das Netzteil Spannung liefert, wird an der gemessenen Spannung erkannt. Ein beim Start schon eingeschaltetes Relais
  braucht keine Statusrückmeldung mehr.
- Ohne Spannungsmessung wird der Relaisstatus nach dem Start gelesen. Kommt kein Status, wird trotzdem gedimmt.
- Behoben: Die Relaissteuerung funktionierte nicht auf Hardware ohne Spannungsmessung.
- Im Handbetrieb über die Frontplatte bleibt das Netzteil-Relais eingeschaltet.

### Hardware und Applikation

- Die Hardware-Varianten legt die Applikation (OAM) fest. Sie stellt den ParameterType `HardwareVariant` bereit und
  setzt `DisplayNumChannels` und die Schalter `HardwareVariantHas…`. Das Modul enthält keine vordefinierten Varianten
  mehr und fällt ohne Angabe auf 16 Kanäle zurück.
- Neu: `op:config` `%LED_HardwareVariantDefault%` legt die Standard-Variante fest (Standard 0, unverändert für
  Applikationen, die ihn nicht setzen).
- Temperatursensor (I2C): wird nur mit Adresse und Typ (TMP100/TMP101 oder TMP102) eingebunden. Behoben: Hardware, die
  nur Bus und Pins definiert, ließ sich nicht bauen. Behoben: Teilte sich der Sensor den Bus mit `OPENKNX_GPIO_WIRE`,
  blieb der TMP100 im 9-Bit-Modus.

### Konsole

- Die Versionsausgabe (`v`) zeigt das Modul mit Version und Commit (`LedModule`), bisher war es ausgeblendet. Log-Präfix
  und Laufzeitstatistik heißen `LedModule` statt `OFM-LedModule`.

## Ältere Versionen

Diese Datei wird ab der Version nach 0.13.0 gepflegt. Ältere Änderungen stehen nur in der Git-Historie.
