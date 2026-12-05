# LLLooper_v2

Ein Audio-Looper mit Drum-Sequenzer für den Teensy 4.1. Das Line-In-Signal und der aktuelle Loop werden über den Audioausgang wiedergegeben; die Drum-Begleitung wird nicht mit aufgenommen.

## Funktionen

- Aufnahme und Wiedergabe von Loops mit jeweils 8 Beats
- Bis zu vier Loops auf der SD-Karte; der zuletzt aufgenommene Loop wird wiedergegeben
- Tempo von 80 bis 180 BPM, über Regler oder externen Sync-Eingang
- Fünf eingebaute Drum-Styles sowie drei benutzerdefinierte Patterns
- 20×4-LCD für Tempo, Main-Volume, Drum-Style, Aufnahmestatus und Sequenzfortschritt

Die Loopdauer richtet sich nach dem Tempo: Bei 120 BPM dauert ein Loop 4 Sekunden. Der interne Aufnahme-Puffer ist auf maximal 7 Sekunden ausgelegt.

## Hardware

- Teensy 4.1 mit Teensy Audio Shield (SGTL5000)
- 20×4-LCD im parallelen 4-Bit-Modus
- Drei Taster, eine REC-LED und drei analoge Potentiometer
- SD-Karte im eingebauten SD-Slot des Teensy 4.1

### Steueranschlüsse

| Funktion | Teensy-Pin |
| --- | ---: |
| START/STOP-Taster | 30 |
| REC-Taster | 31 |
| CLEAR-LOOP-Taster | 32 |
| REC-LED | 33 |
| Externer Sync-Eingang | 34 |
| BPM-Potentiometer | 38 |
| Main-Volume-Potentiometer | 39 |
| Drum-Style-Potentiometer | 40 |
| Drum-Volume-Potentiometer | 41 |
| LCD RS / Enable | 24 / 25 |
| LCD D4 / D5 / D6 / D7 | 26 / 27 / 28 / 29 |

Die Taster werden zwischen dem jeweiligen Eingang und GND angeschlossen (interner Pull-up). Der Sync-Eingang reagiert auf steigende Flanken und darf nur ein 3,3-V-Logiksignal erhalten. Alle angeschlossenen Komponenten benötigen eine gemeinsame Masse.

## Bedienung

- **START/STOP:** Startet oder stoppt den Sequenzer. Beim Stoppen wird eine laufende Aufnahme beendet, aber nicht gespeichert.
- **REC:** Startet den Sequenzer bei Bedarf und fordert eine Aufnahme an. Nach einem Count-in von vier Beats beginnt die Aufnahme am Anfang eines 8-Beat-Loops. Die Aufnahme endet automatisch nach 8 Beats. Ein erneuter Druck während Count-in oder Aufnahme bricht den Vorgang ab; eine abgebrochene Aufnahme wird nicht gespeichert.
- **CLEAR LOOP kurz drücken:** Löscht den letzten Loop. Bei laufendem Sequenzer geschieht das am nächsten Loop-Anfang; bei gestopptem Sequenzer sofort. Ein älterer Loop wird danach wieder zum aktuellen Loop.
- **CLEAR LOOP mindestens 1,5 Sekunden halten:** Löscht alle Loop-Dateien von der SD-Karte. Dieser Vorgang ist nicht rückgängig zu machen.
- **BPM:** Regelt das Tempo zwischen 80 und 180 BPM. Änderungen während der Wiedergabe werden am nächsten Sequenzer-Schritt übernommen.
- **MAIN VOL:** Regelt die Lautstärke des Main-Mixers.
- **DRUM STYLE:** Wählt OFF, Rock, Pop, Hip-hop, Jazz, Blues oder Custom 1–3.
- **DRUM VOL:** Regelt ausschließlich die Lautstärke der Drum-Begleitung.
- **SYNC IN:** Externe Taktimpulse zwischen 80 und 180 BPM übernehmen die Temposteuerung. Wenn der externe Takt ausbleibt, wechselt der Looper zurück zum BPM-Potentiometer.

## SD-Karte und eigene Drum-Patterns

Die SD-Karte muss im eingebauten SD-Slot des Teensy stecken. Loops werden im Kartenstamm als `LOOP1.RAW` bis `LOOP4.RAW` verwaltet. Ohne erkannte SD-Karte ist die Loop-Aufnahme nicht verfügbar.

Optional können im Kartenstamm bis zu drei Textdateien liegen:

- `CUSTOM1.TXT`
- `CUSTOM2.TXT`
- `CUSTOM3.TXT`

Jede Datei enthält genau 48 Bits: drei Zeilen mit je 16 Zeichen (`0` oder `1`). Die Zeilen stehen für Kick, Snare und Hi-Hat; die 16 Stellen entsprechen den Schritten des Patterns. Leerzeichen und Zeilenumbrüche werden ignoriert. Beispiel:

```text
1000100010001000
0000100000001000
1010101010101010
```

Fehlende oder ungültige Dateien werden beim Start über die serielle Schnittstelle gemeldet; der jeweilige Custom-Style bleibt dann ohne geladenes benutzerdefiniertes Pattern.

## Build und Upload

Das Projekt verwendet PlatformIO mit der Umgebung `teensy41`:

```sh
pio run
pio run -t upload
pio device monitor
```

Der serielle Monitor ist auf 9600 Baud eingestellt.
