# USB_Looper – Bedienungsanleitung
**Version 1.0**

Der USB_Looper verbindet einen einfachen Drum-Sequenzer mit einem Audio-Looper. Das Eingangssignal wird durchgeschleift und kann zusammen mit dem aktuell wiedergegebenen Loop aufgenommen werden. Der Drumcomputer läuft separat dazu. Die Einstellungen für Tempo, Drum-Stil und Drum-Lautstärke werden direkt über die Regler vorgenommen; ein Menü ist nicht erforderlich.

## Anschlüsse und Display

Legen Sie eine SD-Karte mit den Loop-Dateien ein und schließen Sie Ihr Audiosignal am Line-Eingang sowie Verstärker oder Kopfhörer am Audioausgang an. Nach dem Einschalten zeigt das 20×4-Display Tempo, Drum-Stil, Aufnahmezustand und Sequenzerstatus an. „REC“ blinkt während einer laufenden Aufnahme; die REC-LED pulsiert im Takt. Ohne erkannte SD-Karte ist die Aufnahme gesperrt.

Der **SYNC IN** nimmt externe Taktimpulse für 60–180 BPM entgegen. Während ein gültiges externes Signal anliegt, folgt der Looper diesem Takt; der BPM-Regler ist dann ohne Wirkung. Bei ausbleibenden Impulsen übernimmt nach kurzer Zeit wieder der interne Takt. Verwenden Sie am Sync-Eingang ausschließlich ein geeignetes 3,3-V-Signal.

## Regler und Tasten

- **BPM** – Stellt das Tempo zwischen 60 und 180 BPM ein. Bei laufendem Sequenzer wird eine Änderung am nächsten Taktschritt übernommen.
- **DRUM STYLE** – Wählt **OFF**, **Rock**, **Pop**, **Hip-hop**, **Jazz** oder **Blues**. Jeder Stil verwendet ein eigenes, wiederholtes 16-Schritt-Drum-Pattern.
- **DRUM VOL** – Regelt die Lautstärke der Drum-Begleitung, nicht die Gesamtlautstärke des Audioausgangs.
- **START/STOP** – Startet oder stoppt den Sequenzer. Ein Druck während einer Aufnahme beendet diese; ein nicht vollständig aufgezeichneter Loop wird dabei nicht gespeichert.
- **REC** – Fordert eine neue Aufnahme an. Ist der Sequenzer gestoppt, startet er automatisch. Nach einem vierschlägigen Einzähler beginnt die Aufnahme am nächsten 8-Beat-Zyklusanfang. Erneutes Drücken während des Einzählers bricht den Auftrag ab; erneutes Drücken während der Aufnahme beendet und verwirft sie.
- **CLEAR LOOP** – Kurz drücken, um den zuletzt aufgenommenen Loop zu löschen. Läuft der Sequenzer, erfolgt das Löschen am nächsten Anfang des 8-Beat-Zyklus. Halten Sie die Taste mindestens **1,5 Sekunden**, um alle Loop-Dateien auf der SD-Karte zu löschen. Dieser Vorgang ist nicht rückgängig zu machen.

## Einen Loop aufnehmen

1. Schließen Sie das Eingangssignal an und starten Sie den Sequenzer mit **START/STOP**. Stellen Sie Tempo und Drum-Stil ein.
2. Drücken Sie **REC**. Der Einzähler gibt vier Beats vor; währenddessen ist ein Metronom-Klick zu hören.
3. Spielen Sie Ihr Audiomaterial ein. Die Aufnahme dauert fest **4 Sekunden** und wird danach automatisch auf der SD-Karte gespeichert und als aktueller Loop verwendet. Das Eingangssignal und der laufende Loop werden dem Aufnahmeweg zugeführt; die Drum-Begleitung wird nicht mit aufgenommen.
4. Drücken Sie **START/STOP**, um die Sequenz anzuhalten. Der Loop wird über die gespeicherten Dateien verwaltet; bis zu vier Slots stehen zur Verfügung. Sind alle Slots belegt, wird beim Speichern ein nicht aktueller Slot ersetzt.

## Wichtige Hinweise

Die Aufnahme ist immer vier Sekunden lang. Das entspricht genau acht Beats bei **120 BPM**; bei anderen Tempi wird die Audiodatei nicht automatisch zeitgedehnt oder -gestaucht. Für eine möglichst passende Wiederholung sollte der Loop daher bei 120 BPM aufgenommen und wiedergegeben werden. Eine kurz gedrückte CLEAR-LOOP-Taste löscht nur den zuletzt aufgenommenen Loop; ältere Loops bleiben erhalten und werden nach dem Löschen des neuesten Loops wieder zum aktuellen Loop.
