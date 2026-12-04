#include "LooperState.h"
#include "LoopRecorder.h"
#include "DrumSequencer.h"
#include "Utilities.h"

static uint8_t recordingStartBeat = 0;
static uint32_t recordedSamples = 0;
static uint32_t recordingTargetSamples = 0;
static uint32_t recordingBpm = 120;
// One Audio block is 128 samples, about 2.9 ms at 44.1 kHz.
static constexpr uint32_t RECORDING_LATENCY_SAMPLES = 128;
int16_t loopBufferRam1[LOOP_RAM1_SAMPLES];
DMAMEM int16_t loopBufferRam2[LOOP_RAM2_SAMPLES];

static void storeLoopSample(uint32_t position, int16_t sample);
static int16_t readLoopSample(uint32_t position);
static void compensateRecordingLatency();

void startRecording(uint8_t startBeat)
{
    if (!sdCardReady) {
        Serial.println("Aufnahme nicht möglich: SD-Karte fehlt");
        return;
    }

    recordingBpm = bpm;
    const uint64_t requestedSamples =
        static_cast<uint64_t>(SAMPLE_RATE) * 60 * BEATS_PER_LOOP /
        recordingBpm;
    if (requestedSamples > LOOP_SAMPLES) {
        Serial.print("Aufnahme nicht möglich: BPM zu niedrig für ");
        Serial.print(LOOP_SECONDS);
        Serial.println("s-Puffer");
        return;
    }

    recordingTargetSamples = static_cast<uint32_t>(requestedSamples);
    recordedSamples = 0;
    recordingStartBeat = startBeat;
    recording = true;
    recLedOn = false;
    nextRecLedBeatMicros = micros();
    recordQueue.begin();
    Serial.println("Aufnahme gestartet (8 Beats)");
}

void stopRecording()
{
    recording = false;
    recLedOn = false;
    digitalWrite(REC_LED, LOW);
    recordQueue.end();

    while (recordQueue.available()) {
        recordQueue.readBuffer();
        recordQueue.freeBuffer();
    }
}

void updateRecording()
{
    while (recording && recordQueue.available()) {
        int16_t* audioBlock = recordQueue.readBuffer();

        for (int i = 0; i < 128; ++i) {
            if (recordedSamples < recordingTargetSamples) {
                storeLoopSample(recordedSamples, audioBlock[i]);
                ++recordedSamples;
            }
        }

        recordQueue.freeBuffer();

        if (recordedSamples >= recordingTargetSamples) {
            stopRecording();
            saveLoopToSD();
        }
    }
}

static void resumeLoopPlayback(bool shouldResume)
{
    if (shouldResume && !playSdRaw1.play(currentLoopFile)) {
        Serial.println("Fehler: Vorheriger Loop konnte nicht wieder gestartet werden");
    }
}

void saveLoopToSD()
{
    Serial.println("Speichere Loop...");

    uint8_t targetSlot = LOOP_FILE_COUNT;

    // Erste freie Loop-Datei suchen
    for (uint8_t i = 0; i < LOOP_FILE_COUNT; i++) {
        if (!SD.exists(LOOP_FILES[i])) {
            targetSlot = i;
            break;
        }
    }

    // Bei voller Karte eine inaktive Loop-Datei ersetzen.
    if (targetSlot == LOOP_FILE_COUNT) {
        for (uint8_t i = 0; i < LOOP_FILE_COUNT; i++) {
            if (LOOP_FILES[i] != currentLoopFile) {
                targetSlot = i;
                break;
            }
        }

        if (targetSlot == LOOP_FILE_COUNT) {
            Serial.println("Fehler: Keine inaktive Loop-Datei zum Überschreiben");
            return;
        }

        Serial.println("Alle 4 Loop-Dateien vorhanden – inaktive Datei wird überschrieben");
    }

    const char* targetFile = LOOP_FILES[targetSlot];
    const bool resumeCurrentLoop = playSdRaw1.isPlaying();
    if (resumeCurrentLoop) {
        playSdRaw1.stop();
    }

    // Zieldatei löschen, falls sie existiert
    if (SD.exists(targetFile) && !SD.remove(targetFile)) {
        Serial.println("Fehler: Alte Loop-Datei konnte nicht gelöscht werden");
        resumeLoopPlayback(resumeCurrentLoop);
        return;
    }
    forgetLoopSlot(targetSlot);

    // Datei öffnen
    File loopFile = SD.open(targetFile, FILE_WRITE);

    if (!loopFile) {
        Serial.println("Fehler: Loop-Datei konnte nicht geöffnet werden");
        resumeLoopPlayback(resumeCurrentLoop);
        return;
    }

    compensateRecordingLatency();

    const uint32_t ram1Samples = recordedSamples < LOOP_RAM1_SAMPLES
        ? recordedSamples
        : LOOP_RAM1_SAMPLES;
    const uint32_t ram2Samples = recordedSamples - ram1Samples;
    const uint32_t ram1Bytes = ram1Samples * sizeof(int16_t);
    const uint32_t ram2Bytes = ram2Samples * sizeof(int16_t);
    const uint32_t bytesToWrite = recordedSamples * sizeof(int16_t);

    uint32_t bytesWritten = loopFile.write(
        reinterpret_cast<const uint8_t*>(loopBufferRam1),
        ram1Bytes
    );
    if (bytesWritten == ram1Bytes && ram2Bytes > 0) {
        bytesWritten += loopFile.write(
            reinterpret_cast<const uint8_t*>(loopBufferRam2),
            ram2Bytes
        );
    }

    loopFile.close();

    // Schreibvorgang prüfen
    if (bytesWritten != bytesToWrite) {
        if (!SD.remove(targetFile)) {
            Serial.println("Fehler: Unvollständige Loop-Datei konnte nicht entfernt werden");
        }
        Serial.println("Fehler: Loop wurde nicht vollständig gespeichert");
        resumeLoopPlayback(resumeCurrentLoop);
        return;
    }

    currentLoopFile = targetFile;
    rememberLoopSlot(targetSlot);
    loopStartBeat = recordingStartBeat;
    loopAvailable = true;
    if (!playSdRaw1.play(currentLoopFile)) {
        Serial.println("Fehler: Gespeicherter Loop konnte nicht gestartet werden");
    } else if (sequencePlaying) {
        const uint32_t beatDurationMicros = 60000000UL / bpm;
        lastBeat = static_cast<uint8_t>(
            ((micros() - sequenceStartMicros) / beatDurationMicros) %
            BEATS_PER_LOOP
        );
    }

    Serial.print("Loop erfolgreich gespeichert: ");
    Serial.println(targetFile);
    Serial.println("Loop gespeichert");
}

void clearLastLoop(bool startPreviousLoop)
{
    if (!sdCardReady) {
        Serial.println("Loop kann nicht gelöscht werden: SD-Karte fehlt");
        return;
    }

    recordingRequest = false;
    countInStarted = false;
    countInElapsedBeats = 0;
    if (recording) {
        stopRecording();
    }

    if (loopHistoryCount == 0) {
        Serial.println("Kein gespeicherter Loop zum Löschen");
        return;
    }

    const uint8_t deletedSlot = loopHistory[loopHistoryCount - 1];
    playSdRaw1.stop();
    if (SD.exists(LOOP_FILES[deletedSlot]) &&
        !SD.remove(LOOP_FILES[deletedSlot])) {
        Serial.print("Fehler: Loop-Datei konnte nicht gelöscht werden: ");
        Serial.println(LOOP_FILES[deletedSlot]);
        if (!playSdRaw1.play(currentLoopFile)) {
            Serial.println("Fehler: Loop konnte nach dem Löschfehler nicht starten");
        }
        return;
    }

    --loopHistoryCount;
    persistLoopHistory();
    recordedSamples = 0;

    if (loopHistoryCount > 0) {
        currentLoopFile = LOOP_FILES[loopHistory[loopHistoryCount - 1]];
        loopAvailable = true;
        loopStartBeat = startPreviousLoop && sequencePlaying
            ? currentSequenceBeat()
            : 0;
        if (startPreviousLoop && !playSdRaw1.play(currentLoopFile)) {
            Serial.println("Fehler: Vorheriger Loop konnte nicht gestartet werden");
        }
        Serial.print("Loop gelöscht; vorheriger Loop aktiv: ");
        Serial.println(currentLoopFile);
    } else {
        loopAvailable = false;
        currentLoopFile = LOOP_FILE;
        loopStartBeat = 0;
        Serial.println("Letzter Loop gelöscht");
    }
}

void clearAllLoops()
{
    if (!sdCardReady) {
        Serial.println("Loops können nicht gelöscht werden: SD-Karte fehlt");
        return;
    }

    recordingRequest = false;
    clearLoopPending = false;
    countInStarted = false;
    countInElapsedBeats = 0;
    if (recording) {
        stopRecording();
    }

    playSdRaw1.stop();
    for (uint8_t i = 0; i < LOOP_FILE_COUNT; ++i) {
        if (SD.exists(LOOP_FILES[i]) && !SD.remove(LOOP_FILES[i])) {
            Serial.print("Fehler: Loop-Datei konnte nicht gelöscht werden: ");
            Serial.println(LOOP_FILES[i]);
            loadLoopHistory();
            if (loopAvailable && !playSdRaw1.play(currentLoopFile)) {
                Serial.println("Fehler: Verbleibender Loop konnte nicht gestartet werden");
            }
            return;
        }
    }

    loopHistoryCount = 0;
    persistLoopHistory();
    loopAvailable = false;
    currentLoopFile = LOOP_FILE;
    loopStartBeat = 0;
    recordedSamples = 0;
    Serial.println("Alle Loops gelöscht");
}

static void storeLoopSample(uint32_t position, int16_t sample)
{
    if (position < LOOP_RAM1_SAMPLES) {
        loopBufferRam1[position] = sample;
    } else {
        loopBufferRam2[position - LOOP_RAM1_SAMPLES] = sample;
    }
}

static int16_t readLoopSample(uint32_t position)
{
    if (position < LOOP_RAM1_SAMPLES) {
        return loopBufferRam1[position];
    }

    return loopBufferRam2[position - LOOP_RAM1_SAMPLES];
}

static void compensateRecordingLatency()
{
    if (recordedSamples <= RECORDING_LATENCY_SAMPLES) {
        return;
    }

    int16_t firstSamples[RECORDING_LATENCY_SAMPLES];
    for (uint32_t i = 0; i < RECORDING_LATENCY_SAMPLES; ++i) {
        firstSamples[i] = readLoopSample(i);
    }

    for (uint32_t i = 0; i < recordedSamples - RECORDING_LATENCY_SAMPLES; ++i) {
        storeLoopSample(i, readLoopSample(i + RECORDING_LATENCY_SAMPLES));
    }

    for (uint32_t i = 0; i < RECORDING_LATENCY_SAMPLES; ++i) {
        storeLoopSample(
            recordedSamples - RECORDING_LATENCY_SAMPLES + i,
            firstSamples[i]
        );
    }
}
