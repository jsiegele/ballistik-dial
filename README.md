# Ballistik-Dial

> [!WARNING]
> **Alle Angaben ohne Gewähr. Benutzung auf eigene Gefahr.**
>
> - Alle Werte sind **Näherungen** eines Rechenmodells und können falsch sein, auch durch Fehler im Programm oder falsche Eingaben.
> - **Vor jedem Einsatz am Schießstand prüfen**, mit der eigenen Waffe und Munition. Die eingebauten Profile sind nur Beispiele.
> - Der Winkelsensor ist noch nicht abgeglichen (flach liegend zeigt er etwa −4 bis −5°).
> - Für jeden Schuss ist allein der Schütze verantwortlich. Soweit gesetzlich zulässig, ist jede Haftung ausgeschlossen.
>   Es gelten die Abschnitte 15 bis 17 der [GPL-3.0](LICENSE).

Klick-Rechner mit Touch-Ring für das Board [Waveshare ESP32-S3-Touch-AMOLED-1.43](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.43).
Er zeigt, wie viele Klicks das Absehen für Entfernung, Winkel, Luftdruck und Temperatur hoch oder tief muss.

Der Rechenkern stammt aus der [Ballistik-App](https://github.com/jsiegele/ballistik), beschränkt auf die Höhe ohne Wind.
Die Android-App kann per Bluetooth Profile schicken und die Anzeige mitlesen. Beide funktionieren auch ohne einander.

## Bedienung

- Schussanzeige: am Ring drehen = Entfernung, hoch oder runter wischen = 5 m mehr oder weniger, 2× tippen = Winkel, 3× tippen = Menü, lang drücken = Zusammenfassung
- Menü und Profile: nach oben oder unten ziehen, tippen = auswählen
- Einstellen: am Ring drehen, hoch oder runter wischen = fein (Entfernung 5 m, sonst 1), tippen = bestätigen;
  beim Winkel übernimmt langes Drücken die Neigung
- Menüpunkt Handy: schaltet Bluetooth für die Liveansicht der App und zum Empfang von Profilen ein; jede neue Verbindung
  am Gerät bestätigen (tippen = ja, wischen = nein)
- BOOT-Taste: wechselt zur Nachtuhr, falls sie im zweiten App-Bereich liegt (0x650000, eigenes, nicht veröffentlichtes Projekt)

Eingebaut sind drei Profile (`src/profiles.h`). Schickt die App eigene, ersetzen sie diese dauerhaft, höchstens acht.

## Bauen und aufspielen

    brew install platformio
    pio run -e dial -t upload

`-e foto` baut eine Prüfversion mit Bildschirmfotos und Fernbedienung über USB (Befehle in `src/main.cpp`).

## Tests

    c++ -std=c++17 test/controls_test.cpp -o /tmp/t && /tmp/t
    c++ -std=c++17 test/tilt_test.cpp -o /tmp/t && /tmp/t
    c++ -std=c++17 test/phone_test.cpp src/ballistics.cpp -o /tmp/t && /tmp/t
    c++ -std=c++17 test/ballistics_test.cpp src/ballistics.cpp -o /tmp/t && /tmp/t

`node test/make_cases.mjs > test/cases.txt` erzeugt die Sollwerte neu und braucht die App daneben in `../balistics`.

## Originalsoftware sichern

Vor dem ersten Aufspielen sichern, danach lässt sie sich jederzeit zurückspielen:

    esptool read-flash 0 0x1000000 werk-16mb.bin
    esptool write-flash 0 werk-16mb.bin

## Lizenz

Copyright (C) 2026 Johann Siegele

Open Source unter der GNU General Public License 3.0 (`LICENSE`), ohne Gewährleistung. Davon ausgenommen ist fremder Code:

- `src/esp_lcd_sh8601.*`: Espressif Systems, [Apache-2.0](LICENSES/Apache-2.0.txt), eine Zeile für ESP-IDF 6 geändert
- `src/read_lcd_id_bsp.*`: [Waveshare](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.43), Apache-2.0, unverändert
- `src/display.cpp`: Panel-Start nach Waveshares Beispiel `07_LVGL_Test`, Apache-2.0, angepasst
- `src/text_*.c`, `src/digits_120.c`: aus der Schrift [Montserrat](https://github.com/JulietaUla/Montserrat) erzeugt,
  Copyright 2024 The Montserrat.Git Project Authors, [SIL Open Font License 1.1](LICENSES/OFL-1.1.txt)

Beim Bauen kommen [LVGL](https://github.com/lvgl/lvgl) (MIT) und [Arduino-ESP32](https://github.com/espressif/arduino-esp32) (LGPL-2.1) dazu.
Die Widerstandstabellen G1 und G7 stammen vom US Army Ballistic Research Laboratory (gemeinfrei).
