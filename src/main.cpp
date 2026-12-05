#include <Arduino.h>
#include <Audio.h>
#include <Bounce.h>
#include <SD.h>
#include <EEPROM.h>
#include <LiquidCrystal.h>
#include "LooperState.h"
#include "LoopRecorder.h"
#include "DrumSequencer.h"
#include "Utilities.h"

const char LOOP_FILE[] = "LOOP1.RAW";
const char LOOP_FILE2[] = "LOOP2.RAW";
const char LOOP_FILE3[] = "LOOP3.RAW";
const char LOOP_FILE4[] = "LOOP4.RAW";
const char* const LOOP_FILES[LOOP_FILE_COUNT] = {
    LOOP_FILE,
    LOOP_FILE2,
    LOOP_FILE3,
    LOOP_FILE4
};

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
uint32_t clearLoopPressedAtMillis = 0;
bool clearLoopLongPressHandled = false;
bool recLedOn = false;
uint32_t nextRecLedBeatMicros = 0;
uint32_t recLedPulseEndMicros = 0;
uint32_t sequenceStartMicros = 0;
int lastStep = -1;
int lastBeat = -1;

uint32_t bpm = 120;
uint32_t pendingBpm = 120;
uint8_t selectedDrumStyle = 0;
uint8_t mainVolumePercent = 0;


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
    pinMode(MAIN_VOL_PIN, INPUT);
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

    //MTP.begin();
    //MTP.addFilesystem(SD, "SD Card");

    sdCardReady = SD.begin(SD_CS);
    if (sdCardReady) {
        loadLoopHistory();
        loadCustomPatterns();
        Serial.println("SD-Karte OK");
    } else {
        Serial.println("SD-Karte nicht gefunden");
    }

    Serial.println("USB_Looper bereit");
}

void loop()
{
   // MTP.loop(); // Perform media access when PC wants access
    startButton.update();
    recordButton.update();
    clearLoopButton.update();

    uint32_t nowMicros = micros();
    uint32_t nowMillis = millis();

    if (startButton.fallingEdge()) {
        if (sequencePlaying) {
            sequencePlaying = false;
            playSdRaw1.stop();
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
    updateDrumVol();
    updateVol();
    updateDisplay(selectedDrumStyle);
}
