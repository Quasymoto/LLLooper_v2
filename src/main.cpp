#include <Arduino.h>
#include <Audio.h>
#include <Bounce.h>
#include <SD.h>
#include <EEPROM.h>
#include "AudioSampleKick.h"  
#include "AudioSampleSnare.h"  
#include "AudioSampleHihat.h"  
#include <LiquidCrystal.h>



const uint8_t START_BUTTON_PIN = 30;
const uint8_t RECORD_BUTTON_PIN = 31;
const uint8_t CLEAR_LOOP_BUTTON_PIN = 32;
const uint8_t SD_CS = BUILTIN_SDCARD;
const uint32_t BUTTON_DEBOUNCE_MS = 25;
const uint32_t CLEAR_LOOP_LONG_PRESS_MS = 1500;
const uint32_t REC_LED_PULSE_US = 80000;
const uint8_t REC_LED = 33;
const uint8_t BPM_POT_PIN = 38;
const uint8_t DRUM_STYLE_POT_PIN = 40;
const uint8_t SYNC_IN_PIN = 34;
const uint8_t DRUM_VOL_PIN = 41;

constexpr uint8_t LCD_RS = 24;
constexpr uint8_t LCD_ENABLE = 25;
constexpr uint8_t LCD_D4 = 26;
constexpr uint8_t LCD_D5 = 27;
constexpr uint8_t LCD_D6 = 28;
constexpr uint8_t LCD_D7 = 29;

const uint32_t SAMPLE_RATE = 44100;
const uint32_t MIN_BPM = 60;
const uint32_t MAX_BPM = 180;
const uint32_t BPM_DEADBAND = 2;
const uint32_t MIN_SYNC_BPM = 60;
const uint32_t MAX_SYNC_BPM = 180;
const uint32_t MIN_SYNC_INTERVAL_US =
    60000000UL / MAX_SYNC_BPM;
const uint32_t MAX_SYNC_INTERVAL_US =
    60000000UL / MIN_SYNC_BPM;
const uint32_t BEATS_PER_LOOP = 8;
const uint32_t SAMPLES_PER_BEAT = SAMPLE_RATE * 60 / 120;
const uint32_t LOOP_SAMPLES = SAMPLES_PER_BEAT * BEATS_PER_LOOP;
const char LOOP_FILE[] = "LOOP1.RAW";
const char LOOP_FILE2[] = "LOOP2.RAW";
const char LOOP_FILE3[] = "LOOP3.RAW";
const char LOOP_FILE4[] = "LOOP4.RAW";
const char* const LOOP_FILES[] = {
    LOOP_FILE,
    LOOP_FILE2,
    LOOP_FILE3,
    LOOP_FILE4
};
const uint8_t LOOP_FILE_COUNT = 4;
constexpr uint8_t LOOP_HISTORY_MAGIC = 0x4C;
constexpr int LOOP_HISTORY_EEPROM_ADDRESS = 0;
constexpr uint8_t INVALID_LOOP_SLOT = 0xFF;

const uint8_t KICK_PATTERNS[5][16] = {
    {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}, // Rock
    {1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 0}, // Pop
    {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0}, // Hip-hop
    {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0}, // Jazz
    {1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0}  // Blues
};
const uint8_t SNARE_PATTERNS[5][16] = {
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, // Rock
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, // Pop
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, // Hip-hop
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0}, // Jazz
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}  // Blues
};
const uint8_t HIHAT_PATTERNS[5][16] = {
    {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0}, // Rock
    {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0}, // Pop
    {1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1}, // Hip-hop
    {1, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 1}, // Jazz
    {1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1}  // Blues
};
const char* const DRUM_STYLE_NAMES[6] = {
    "OFF", "Rock", "Pop", "Hip-hop", "Jazz", "Blues"
};

uint32_t bpm = 120;
uint32_t pendingBpm = 120;
uint8_t selectedDrumStyle = 0;


// 4 Sekunden Mono-Audio bei 44,1 kHz.
DMAMEM int16_t loopBuffer[LOOP_SAMPLES];


// GUItool: begin automatically generated code
AudioPlayMemory          hiHat;          //xy=287,637
AudioSynthWaveform       waveform;       //xy=289,261
AudioPlayMemory          kick;           //xy=415,530
AudioPlayMemory          snare;          //xy=417,581
AudioEffectEnvelope      hiHatEnvelope;  //xy=428,633
AudioSynthSimpleDrum     tom;            //xy=431,687
AudioEffectEnvelope      MetronomeEnvelope; //xy=513,262
AudioInputI2S            i2s1;           //xy=585,428
AudioPlaySdRaw           playSdRaw1;     //xy=627,504
AudioMixer4              drumMixer;      //xy=635,587
AudioMixer4              mixerR;         //xy=836,398
AudioMixer4              mixerL;         //xy=842,500
AudioMixer4              recordMixer;    //xy=861,600
AudioRecordQueue         recordQueue;    //xy=1031,598
AudioOutputI2S           i2s2;           //xy=1048,380
AudioConnection          patchCord1(hiHat, hiHatEnvelope);
AudioConnection          patchCord2(waveform, MetronomeEnvelope);
AudioConnection          patchCord3(kick, 0, drumMixer, 0);
AudioConnection          patchCord4(snare, 0, drumMixer, 1);
AudioConnection          patchCord5(hiHatEnvelope, 0, drumMixer, 2);
AudioConnection          patchCord6(tom, 0, drumMixer, 3);
AudioConnection          patchCord7(MetronomeEnvelope, 0, mixerR, 3);
AudioConnection          patchCord8(MetronomeEnvelope, 0, mixerL, 3);
AudioConnection          patchCord9(i2s1, 0, mixerR, 0);
AudioConnection          patchCord10(i2s1, 0, recordMixer, 0);
AudioConnection          patchCord11(i2s1, 1, mixerL, 0);
AudioConnection          patchCord12(i2s1, 1, recordMixer, 1);
AudioConnection          patchCord13(playSdRaw1, 0, mixerR, 2);
AudioConnection          patchCord14(playSdRaw1, 0, mixerL, 2);
AudioConnection          patchCord15(playSdRaw1, 0, recordMixer, 2);
AudioConnection          patchCord16(drumMixer, 0, mixerL, 1);
AudioConnection          patchCord17(drumMixer, 0, mixerR, 1);
AudioConnection          patchCord18(mixerR, 0, i2s2, 0);
AudioConnection          patchCord19(mixerL, 0, i2s2, 1);
AudioConnection          patchCord20(recordMixer, recordQueue);
AudioControlSGTL5000     sgtl5000_1;     //xy=350,440
// GUItool: end automatically generated code

LiquidCrystal lcd(LCD_RS, LCD_ENABLE, LCD_D4, LCD_D5, LCD_D6, LCD_D7);


AudioAnalyzePeak peakL;
AudioAnalyzePeak peakR;

AudioConnection patchPeakL(i2s1, 0, peakL, 0);
AudioConnection patchPeakR(i2s1, 1, peakR, 0);


Bounce startButton(START_BUTTON_PIN, BUTTON_DEBOUNCE_MS);
Bounce recordButton(RECORD_BUTTON_PIN, BUTTON_DEBOUNCE_MS);
Bounce clearLoopButton(CLEAR_LOOP_BUTTON_PIN, BUTTON_DEBOUNCE_MS);

bool sdCardReady = false;
bool sequencePlaying = false;
bool recording = false;
bool loopAvailable = false;
bool recordingRequest = false;
bool countInStarted = false;
bool clearLoopPending = false;
uint8_t countInElapsedBeats = 0;
const char* currentLoopFile = LOOP_FILE;
uint8_t loopHistory[LOOP_FILE_COUNT] = {};
uint8_t loopHistoryCount = 0;
uint8_t loopStartBeat = 0;
uint8_t recordingStartBeat = 0;
uint32_t clearLoopPressedAtMillis = 0;
bool clearLoopLongPressHandled = false;
bool recLedOn = false;
uint32_t recordedSamples = 0;
uint32_t nextRecLedBeatMicros = 0;
uint32_t recLedPulseEndMicros = 0;
uint32_t sequenceStartMicros = 0;
int lastStep = -1;
int lastBeat = -1;
volatile uint32_t pendingSyncPulseMicros = 0;
volatile bool syncPulsePending = false;
uint32_t lastSyncPulseMicros = 0;
uint32_t lastExternalSyncMicros = 0;
bool externalSyncActive = false;

void startRecording(uint8_t startBeat);
void stopRecording();
void saveLoopToSD();
void clearLastLoop(bool startPreviousLoop = true);
void clearAllLoops();
void loadLoopHistory();
void persistLoopHistory();
void forgetLoopSlot(uint8_t slot);
void rememberLoopSlot(uint8_t slot);
bool loopHistoryContains(uint8_t slot);
uint8_t currentSequenceBeat();
void updateRecording();
void updateBpm();
void updateSequence(uint32_t nowMicros);
void playDrumStep(uint8_t step);
void updateDrumStyle();
void playMetronome(uint8_t step);
void updateDisplay(uint8_t genreIndex);
void updateRecordLed();
void updateDrumVol();
void updateSyncIn();
void startSequence(uint32_t nowMicros);

void syncPulseIsr()
{
    pendingSyncPulseMicros = micros();
    syncPulsePending = true;
}

bool loopHistoryContains(uint8_t slot)
{
    for (uint8_t i = 0; i < loopHistoryCount; ++i) {
        if (loopHistory[i] == slot) {
            return true;
        }
    }

    return false;
}

void persistLoopHistory()
{
    EEPROM.update(LOOP_HISTORY_EEPROM_ADDRESS, INVALID_LOOP_SLOT);
    EEPROM.update(LOOP_HISTORY_EEPROM_ADDRESS + 1, loopHistoryCount);

    for (uint8_t i = 0; i < LOOP_FILE_COUNT; ++i) {
        const uint8_t slot =
            i < loopHistoryCount ? loopHistory[i] : INVALID_LOOP_SLOT;
        EEPROM.update(LOOP_HISTORY_EEPROM_ADDRESS + 2 + i, slot);
    }

    EEPROM.update(LOOP_HISTORY_EEPROM_ADDRESS, LOOP_HISTORY_MAGIC);
}

void forgetLoopSlot(uint8_t slot)
{
    for (uint8_t i = 0; i < loopHistoryCount; ++i) {
        if (loopHistory[i] == slot) {
            for (uint8_t j = i + 1; j < loopHistoryCount; ++j) {
                loopHistory[j - 1] = loopHistory[j];
            }
            --loopHistoryCount;
            persistLoopHistory();
            return;
        }
    }
}

void rememberLoopSlot(uint8_t slot)
{
    if (slot >= LOOP_FILE_COUNT) {
        return;
    }

    for (uint8_t i = 0; i < loopHistoryCount; ++i) {
        if (loopHistory[i] == slot) {
            for (uint8_t j = i + 1; j < loopHistoryCount; ++j) {
                loopHistory[j - 1] = loopHistory[j];
            }
            --loopHistoryCount;
            break;
        }
    }

    if (loopHistoryCount == LOOP_FILE_COUNT) {
        for (uint8_t i = 1; i < loopHistoryCount; ++i) {
            loopHistory[i - 1] = loopHistory[i];
        }
        --loopHistoryCount;
    }

    loopHistory[loopHistoryCount++] = slot;
    persistLoopHistory();
}

void loadLoopHistory()
{
    loopHistoryCount = 0;
    const uint8_t storedCount =
        EEPROM.read(LOOP_HISTORY_EEPROM_ADDRESS + 1);
    bool storedHistoryValid =
        EEPROM.read(LOOP_HISTORY_EEPROM_ADDRESS) == LOOP_HISTORY_MAGIC &&
        storedCount <= LOOP_FILE_COUNT;
    bool historyChanged = !storedHistoryValid;

    if (storedHistoryValid) {
        for (uint8_t i = 0; i < storedCount; ++i) {
            const uint8_t slot =
                EEPROM.read(LOOP_HISTORY_EEPROM_ADDRESS + 2 + i);
            if (slot >= LOOP_FILE_COUNT) {
                loopHistoryCount = 0;
                historyChanged = true;
                break;
            }
            if (SD.exists(LOOP_FILES[slot]) && !loopHistoryContains(slot)) {
                loopHistory[loopHistoryCount++] = slot;
            }
        }
        if (loopHistoryCount != storedCount) {
            historyChanged = true;
        }
    }

    for (uint8_t slot = 0; slot < LOOP_FILE_COUNT; ++slot) {
        if (SD.exists(LOOP_FILES[slot]) && !loopHistoryContains(slot)) {
            loopHistory[loopHistoryCount++] = slot;
            historyChanged = true;
        }
    }

    if (historyChanged) {
        persistLoopHistory();
    }

    if (loopHistoryCount > 0) {
        currentLoopFile = LOOP_FILES[loopHistory[loopHistoryCount - 1]];
        loopAvailable = true;
    } else {
        currentLoopFile = LOOP_FILE;
        loopAvailable = false;
    }
    loopStartBeat = 0;
}

uint8_t currentSequenceBeat()
{
    if (!sequencePlaying) {
        return 0;
    }

    const uint32_t beatDurationMicros = 60000000UL / bpm;
    return static_cast<uint8_t>(
        ((micros() - sequenceStartMicros) / beatDurationMicros) %
        BEATS_PER_LOOP
    );
}

void setup()
{
    Serial.begin(9600);
    AudioMemory(60);

    if (sgtl5000_1.enable()) {
        sgtl5000_1.inputSelect(AUDIO_INPUT_LINEIN);
        sgtl5000_1.lineInLevel(5);
        Serial.println("Audio-Codec aktiviert, Line In ausgewaehlt");
    } else {
        Serial.println("Fehler: Audio-Codec konnte nicht aktiviert werden");
    }

    pinMode(START_BUTTON_PIN, INPUT_PULLUP);
    pinMode(RECORD_BUTTON_PIN, INPUT_PULLUP);
    pinMode(CLEAR_LOOP_BUTTON_PIN, INPUT_PULLUP);
    pinMode(BPM_POT_PIN, INPUT);
    pinMode(DRUM_VOL_PIN, INPUT);
    pinMode(DRUM_STYLE_POT_PIN, INPUT);
    pinMode(REC_LED, OUTPUT);
    digitalWrite(REC_LED, LOW);
    pinMode(SYNC_IN_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(SYNC_IN_PIN),
                    syncPulseIsr, RISING);

    lcd.begin(20, 4);
    lcd.clear();
  
    mixerL.gain(0, 0.7f);
    mixerL.gain(1, 0.7f);
    mixerL.gain(2, 0.7f);
    mixerL.gain(3, 0.7f);
    mixerR.gain(0, 0.7f);
    mixerR.gain(1, 0.7f);
    mixerR.gain(2, 0.7f);
    mixerR.gain(3, 0.7f);
    drumMixer.gain(0, 1.0f);
    drumMixer.gain(1, 1.0f);
    drumMixer.gain(2, 1.0f);
    drumMixer.gain(3, 1.0f);
    recordMixer.gain(0, 1.0f);
    recordMixer.gain(1, 1.0f);

   /* kick.frequency(60);
    kick.length(180);
    kick.secondMix(0.0f);
    kick.pitchMod(0.6f);

    hiHat.frequency(3000);
    hiHat.length(70);
    hiHat.secondMix(0.0f);
    hiHat.pitchMod(0.0f); */

    hiHatEnvelope.attack(1);
    hiHatEnvelope.hold(0);
    hiHatEnvelope.decay(35);
    hiHatEnvelope.sustain(0.0f);
    hiHatEnvelope.release(5);

    MetronomeEnvelope.attack(1);
    MetronomeEnvelope.hold(0);
    MetronomeEnvelope.decay(35);
    MetronomeEnvelope.sustain(0);
    MetronomeEnvelope.release(5);

    tom.frequency(200);
    tom.length(100);
    tom.secondMix(50);
    tom.pitchMod(0.3);

    sdCardReady = SD.begin(SD_CS);
    if (sdCardReady) {
        loadLoopHistory();
        Serial.println("SD-Karte OK");
    } else {
        Serial.println("SD-Karte nicht gefunden");
    }

    Serial.println("USB_Looper bereit");
}

void loop()
{

    startButton.update();
    recordButton.update();
    clearLoopButton.update();

    uint32_t nowMicros = micros();
    uint32_t nowMillis = millis();

    if (startButton.fallingEdge()) {
        if (sequencePlaying) {
            sequencePlaying = false;
            recordingRequest = false;
            countInStarted = false;
            countInElapsedBeats = 0;
            Serial.println("Sequenz gestoppt");
            stopRecording();
        } else {
            startSequence(nowMicros);
        }
    }

    if (recordButton.fallingEdge()) {
        if (recording) {
            stopRecording();
            recordingRequest = false;
            countInStarted = false;
            countInElapsedBeats = 0;
            Serial.println("Aufnahme abgebrochen");
        } else if (recordingRequest) {
            recordingRequest = false;
            countInStarted = false;
            countInElapsedBeats = 0;
            Serial.println("Count-in abgebrochen");
        } else if (!sdCardReady) {
            Serial.println("Aufnahme nicht möglich: SD-Karte fehlt");
        } else {
            recordingRequest = true;
            countInStarted = false;
            countInElapsedBeats = 0;
            Serial.println("Record angefordert");
            if (!sequencePlaying) {
                startSequence(nowMicros);
            }
        }
    }

    if (clearLoopButton.fallingEdge()) {
        clearLoopPressedAtMillis = nowMillis;
        clearLoopLongPressHandled = false;
    }

    if (!clearLoopLongPressHandled &&
        clearLoopButton.read() == LOW &&
        nowMillis - clearLoopPressedAtMillis >= CLEAR_LOOP_LONG_PRESS_MS) {
        clearLoopLongPressHandled = true;
        clearAllLoops();
    }

    if (clearLoopButton.risingEdge() && !clearLoopLongPressHandled) {
        clearLoopLongPressHandled = true;
        if (nowMillis - clearLoopPressedAtMillis >=
            CLEAR_LOOP_LONG_PRESS_MS) {
            clearAllLoops();
        } else if (sequencePlaying) {
            clearLoopPending = true;
            Serial.println("Loop löschen am nächsten Beat 0 angefordert");
        } else {
            clearLastLoop();
        }
    }


    updateSyncIn();
    if (!externalSyncActive) {
        updateBpm();
    }
    updateRecording();
    updateSequence(micros());
    updateDrumStyle();
    updateRecordLed();
    updateDisplay(selectedDrumStyle);
    updateDrumVol();
}

void startRecording(uint8_t startBeat)
{
    if (!sdCardReady) {
        Serial.println("Aufnahme nicht möglich: SD-Karte fehlt");
        return;
    }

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
            if (recordedSamples < LOOP_SAMPLES) {
                loopBuffer[recordedSamples] = audioBlock[i];
                ++recordedSamples;
            }
        }

        recordQueue.freeBuffer();

        if (recordedSamples >= LOOP_SAMPLES) {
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

    // Daten schreiben
    uint32_t bytesToWrite = LOOP_SAMPLES * sizeof(loopBuffer[0]);

    uint32_t bytesWritten = loopFile.write(
        reinterpret_cast<const uint8_t*>(loopBuffer),
        bytesToWrite
    );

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

void updateSyncIn()
{
    uint32_t pulseTimeMicros = 0;
    bool newPulse = false;

    noInterrupts();
    if (syncPulsePending) {
        pulseTimeMicros = pendingSyncPulseMicros;
        syncPulsePending = false;
        newPulse = true;
    }
    interrupts();

    if (newPulse) {
        if (lastSyncPulseMicros != 0) {
            const uint32_t pulseInterval =
                pulseTimeMicros - lastSyncPulseMicros;

            if (pulseInterval >= MIN_SYNC_INTERVAL_US &&
                pulseInterval <= MAX_SYNC_INTERVAL_US) {
                uint32_t newBpm = 60000000UL / pulseInterval;
                if (newBpm < MIN_SYNC_BPM) {
                    newBpm = MIN_SYNC_BPM;
                } else if (newBpm > MAX_SYNC_BPM) {
                    newBpm = MAX_SYNC_BPM;
                }

                if (!externalSyncActive) {
                    externalSyncActive = true;
                    Serial.println("Sync-In aktiv");
                }

                const uint32_t oldBeatDuration =
                    60000000UL / bpm;
                const uint32_t newBeatDuration =
                    60000000UL / newBpm;
                const uint64_t oldBarDuration =
                    static_cast<uint64_t>(oldBeatDuration) * BEATS_PER_LOOP;
                const uint32_t elapsedInBar =
                    static_cast<uint32_t>(
                        (pulseTimeMicros - sequenceStartMicros) %
                        oldBarDuration);
                const uint32_t newElapsedInBar =
                    static_cast<uint32_t>(
                        static_cast<uint64_t>(elapsedInBar) *
                        newBeatDuration / oldBeatDuration);

                sequenceStartMicros =
                    pulseTimeMicros - newElapsedInBar;
                bpm = newBpm;
                pendingBpm = newBpm;
                lastExternalSyncMicros = pulseTimeMicros;
            }
        }

        lastSyncPulseMicros = pulseTimeMicros;
    }

    if (externalSyncActive) {
        const uint32_t beatDuration = 60000000UL / bpm;
        if (micros() - lastExternalSyncMicros > beatDuration * 5UL / 2UL) {
            externalSyncActive = false;
            lastSyncPulseMicros = 0;
            Serial.println("Sync-In verloren");
        }
    }
}

void updateBpm()
{

    uint32_t potTotal = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        potTotal += analogRead(BPM_POT_PIN);
    }

    const uint32_t potValue = potTotal / 8;
    const uint32_t newBpm = map(potValue, 0, 1023, MIN_BPM, MAX_BPM);
    const int32_t bpmDelta =
        static_cast<int32_t>(newBpm) - static_cast<int32_t>(pendingBpm);

    if (abs(bpmDelta) < static_cast<int32_t>(BPM_DEADBAND)) {
        return;
    }

    pendingBpm = newBpm;
    if (!sequencePlaying) {
        bpm = pendingBpm;
        Serial.print("BPM: ");
        Serial.println(bpm);
    }

}

void updateSequence(uint32_t nowMicros)
{
    if (!sequencePlaying) {
        return;
    }

    const uint32_t beatDurationMicros = 60000000UL / bpm;
    const uint32_t stepDurationMicros = beatDurationMicros / 4;
    uint32_t elapsedMicros = nowMicros - sequenceStartMicros;
    uint8_t step = (elapsedMicros / stepDurationMicros) % 16;
    uint8_t beat = (elapsedMicros / beatDurationMicros) % BEATS_PER_LOOP;

    if (step != lastStep && pendingBpm != bpm) {
        const uint32_t loopStep =
            (elapsedMicros / stepDurationMicros) % (BEATS_PER_LOOP * 4);
        bpm = pendingBpm;

        const uint32_t newStepDurationMicros = (60000000UL / bpm) / 4;
        sequenceStartMicros = nowMicros - loopStep * newStepDurationMicros;

        elapsedMicros = nowMicros - sequenceStartMicros;
        step = (elapsedMicros / newStepDurationMicros) % 16;
        beat = (elapsedMicros / (60000000UL / bpm)) % BEATS_PER_LOOP;
    }

    if (beat != lastBeat) {
        lastBeat = beat;
        if (recordingRequest) {
            if (!countInStarted) {
                if (beat == BEATS_PER_LOOP / 2) {
                    countInStarted = true;
                    countInElapsedBeats = 0;
                }
            } else {
                ++countInElapsedBeats;
                if (countInElapsedBeats >= 4) {
                    recordingRequest = false;
                    countInStarted = false;
                    countInElapsedBeats = 0;
                    startRecording(0);
                }
            }
        }

        if (beat == 0 && clearLoopPending) {
            clearLoopPending = false;
            clearLastLoop(false);
        }

        if (beat == loopStartBeat && loopAvailable) {
            playSdRaw1.stop();
            playSdRaw1.play(currentLoopFile);
        }
    }

    if (step != lastStep) {
        lastStep = step;
        if (!recordingRequest) {
            playDrumStep(step);
        }

        if (step % 4 == 0 && countInStarted) {
            playMetronome(step);
        }
    }
}

void startSequence(uint32_t nowMicros)
{
    sequencePlaying = true;
    sequenceStartMicros = nowMicros;
    lastStep = -1;
    lastBeat = -1;
    Serial.println("Sequenz gestartet");
}

void playDrumStep(uint8_t step)
{
    if (step >= 16 || selectedDrumStyle == 0) {
        return;
    }

    const uint8_t patternIndex = selectedDrumStyle - 1;

    if (KICK_PATTERNS[patternIndex][step]) {
        kick.play(AudioSampleKick);
    } 

    if (SNARE_PATTERNS[patternIndex][step]) {
        snare.play(AudioSampleSnare);
    }

    if (HIHAT_PATTERNS[patternIndex][step]) {
        hiHat.play(AudioSampleHihat);
        hiHatEnvelope.noteOn();
    }

}
void updateDrumStyle()
{
    uint32_t potTotal = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        potTotal += analogRead(DRUM_STYLE_POT_PIN);
    }

    const uint32_t potValue = potTotal / 8;
    constexpr uint32_t OFF_THRESHOLD = 48;
    uint8_t newStyle = 0;

    if (potValue > OFF_THRESHOLD) {
        newStyle = 1 + ((potValue - OFF_THRESHOLD) * 5UL) /
                           (1024UL - OFF_THRESHOLD);
        if (newStyle > 5) {
            newStyle = 5;
        }
    }

    if (newStyle != selectedDrumStyle) {
        selectedDrumStyle = newStyle;
        Serial.print("Drum-Style: ");
        Serial.println(DRUM_STYLE_NAMES[selectedDrumStyle]);
    }
}

static void writeDisplayLine(uint8_t row, const char* text)
{
    lcd.setCursor(0, row);

    uint8_t length = 0;
    while (length < 20 && text[length] != '\0') {
        lcd.write(text[length]);
        ++length;
    }

    while (length < 20) {
        lcd.write(' ');
        ++length;
    }
}

void updateDisplay(uint8_t genreIndex)
{
    static uint32_t lastBlinkMillis = 0;
    static uint32_t displayedBpm = UINT32_MAX;
    static uint8_t displayedGenre = UINT8_MAX;
    static uint8_t displayedRecording = UINT8_MAX;
    static uint8_t displayedSequence = UINT8_MAX;
    static bool recVisible = true;
    static bool displayedRecVisible = false;

    const uint32_t now = millis();

    if (genreIndex >= 6) {
        genreIndex = 0;
    }

    if (recording) {
        if (displayedRecording != 1) {
            recVisible = true;
            lastBlinkMillis = now;
        } else if (now - lastBlinkMillis >= 500) {
            recVisible = !recVisible;
            lastBlinkMillis = now;
        }
    } else {
        recVisible = false;
    }

    if (displayedBpm != bpm) {
        char line[21];
        snprintf(line, sizeof(line), "BPM: %lu",
                 static_cast<unsigned long>(bpm));
        writeDisplayLine(0, line);
        displayedBpm = bpm;
    }

    if (displayedGenre != genreIndex) {
        char line[21];
        snprintf(line, sizeof(line), "GENRE: %s",
                 DRUM_STYLE_NAMES[genreIndex]);
        writeDisplayLine(1, line);
        displayedGenre = genreIndex;
    }

    const uint8_t recordingState = recording ? 1 : 0;
    if (displayedRecording != recordingState ||
        (recording && displayedRecVisible != recVisible)) {
        writeDisplayLine(2, recording ? (recVisible ? "REC" : "") : "REC: OFF");
        displayedRecording = recordingState;
        displayedRecVisible = recVisible;
    }

    const uint8_t sequenceState = sequencePlaying ? 1 : 0;
    if (displayedSequence != sequenceState) {
        writeDisplayLine(3, sequencePlaying ? "SEQ: PLAYING" : "SEQ: STOPPED");
        displayedSequence = sequenceState;
    }
}

void updateRecordLed()
{
    if (!recording) {
        if (recLedOn) {
            digitalWrite(REC_LED, LOW);
            recLedOn = false;
        }
        return;
    }

    const uint32_t nowMicros = micros();
    if (recLedOn &&
        static_cast<int32_t>(nowMicros - recLedPulseEndMicros) >= 0) {
        digitalWrite(REC_LED, LOW);
        recLedOn = false;
    }

    if (!recLedOn &&
        static_cast<int32_t>(nowMicros - nextRecLedBeatMicros) >= 0) {
        digitalWrite(REC_LED, HIGH);
        recLedOn = true;
        recLedPulseEndMicros = nowMicros + REC_LED_PULSE_US;
        nextRecLedBeatMicros = nowMicros + 60000000UL / bpm;
    }
}

void playMetronome(uint8_t step)
{
    if(step % 16 == 0) {
        waveform.frequency(1500);
        MetronomeEnvelope.decay(45);
        waveform.amplitude(0.75f);
    } else {
        waveform.frequency(1000);
        MetronomeEnvelope.decay(35);
        waveform.amplitude(0.45f);
    }
    MetronomeEnvelope.noteOn();
//    MetronomeEnvelope.noteOff();
}

void updateDrumVol()
{
    uint32_t potTotal = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        potTotal += analogRead(DRUM_VOL_PIN);
    }

    const uint32_t potValue = potTotal / 8; // Mittelwert Bildung
    const int drumVol = map(potValue, 0, 1023, 0, 100); //Mappe den Poti Bereich von 0,1024 auf 0,100

    static int lastDrumVol = -1;
    if (drumVol == lastDrumVol) {
        return;
    }

    const float gain = drumVol / 100.0f;
    drumMixer.gain(0, gain);
    drumMixer.gain(1, gain);
    drumMixer.gain(2, gain);
    drumMixer.gain(3, gain);
    lastDrumVol = drumVol;
}