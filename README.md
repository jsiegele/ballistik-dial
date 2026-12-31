# Ballistik-Dial

Klick-Rechner für das Waveshare ESP32-S3-Touch-AMOLED-1.43. Der Rechenkern stammt aus der
[Ballistik-App](https://github.com/jsiegele/ballistik), beschränkt auf die Höhe ohne Wind.

**Vor dem Schießen am Stand bestätigen.** Der Winkelsensor ist noch nicht abgeglichen (flach liegend etwa −4 bis −5°).

## Bedienung

- Schussanzeige: am Ring drehen = Entfernung, hoch oder runter wischen = 5 m mehr oder weniger, 2× tippen = Winkel, 3× tippen = Menü, lang drücken = Zusammenfassung
- Menü und Profile: nach oben oder unten ziehen, tippen = auswählen
- Einstellen: am Ring drehen, hoch oder runter wischen = fein (Entfernung 5 m, sonst 1), tippen = bestätigen;
  beim Winkel übernimmt langes Drücken die Neigung
- BOOT-Taste: wechselt zur Nachtuhr, die im zweiten App-Bereich liegt (0x650000, eigenes Projekt)

Die Profile stehen in `src/profiles.h`.

## Bauen und aufspielen

    brew install platformio
    pio run -e dial -t upload

`-e foto` baut eine Prüfversion mit Bildschirmfotos und Fernbedienung über USB (Befehle in `src/main.cpp`).

## Tests

    c++ -std=c++17 test/controls_test.cpp -o /tmp/t && /tmp/t
    c++ -std=c++17 test/tilt_test.cpp -o /tmp/t && /tmp/t
    c++ -std=c++17 test/ballistics_test.cpp src/ballistics.cpp -o /tmp/t && /tmp/t

`node test/make_cases.mjs > test/cases.txt` erzeugt die Sollwerte neu und braucht die App daneben in `../balistics`.

## Nicht im Repo

`sicherung/werk-16mb.bin` (Originalsoftware des Boards) liegt nur lokal.
Zurückspielen: `esptool --port /dev/cu.usbmodem1101 write-flash 0 sicherung/werk-16mb.bin`

## Fremder Code

`esp_lcd_sh8601.*` und `read_lcd_id_bsp.*` sowie der Panel-Start in `display.cpp` stammen von Espressif und Waveshare (Apache-2.0).
