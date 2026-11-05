#include <Arduino.h>
#include <Audio.h>
#include <Bounce.h>
#include <SD.h>

#include "AudioSampleKick.h"  
#include "AudioSampleSnare.h"  
#include "AudioSampleHihat.h"  



const uint8_t START_BUTTON_PIN = 30;
const uint8_t RECORD_BUTTON_PIN = 31;
const uint8_t CLEAR_LOOP_BUTTON_PIN = 32;
const uint8_t SD_CS = BUILTIN_SDCARD;
const uint32_t BUTTON_DEBOUNCE_MS = 25;
const uint8_t REC_LED = 28;

const uint32_t SAMPLE_RATE = 44100;
const uint8_t BPM_POT_PIN = 38;
const uint32_t MIN_BPM = 60;
const uint32_t MAX_BPM = 180;
const uint32_t BPM_DEADBAND = 2;
const uint32_t BEATS_PER_LOOP = 8;
const uint32_t SAMPLES_PER_BEAT = SAMPLE_RATE * 60 / 120;
const uint32_t LOOP_SAMPLES = SAMPLES_PER_BEAT * BEATS_PER_LOOP;
const char LOOP_FILE[] = "LOOP.RAW";

uint32_t bpm = 120;
uint32_t pendingBpm = 120;

// 4 Sekunden Mono-Audio bei 44,1 kHz.
DMAMEM int16_t loopBuffer[LOOP_SAMPLES];


#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>

// GUItool: begin automatically generated code
AudioPlayMemory          hiHat;          //xy=739.4666748046875,710
AudioPlayMemory          kick;           //xy=867.4666748046875,603
AudioPlayMemory          snare;          //xy=869.4666748046875,654
AudioEffectEnvelope      hiHatEnvelope;  //xy=880.4666748046875,706
AudioSynthSimpleDrum     tom;            //xy=883.4666748046875,760
AudioInputI2S            i2s1;           //xy=1037.4666748046875,501
AudioPlaySdRaw           playSdRaw1;     //xy=1079.4666748046875,577
AudioMixer4              drumMixer;      //xy=1087.4666748046875,660
AudioMixer4              mixerR;         //xy=1288.4666748046875,471
AudioMixer4              mixerL;         //xy=1294.4666748046875,573
AudioMixer4              recordMixer;    //xy=1301.4666748046875,668
AudioRecordQueue         recordQueue;    //xy=1479.4666748046875,668
AudioOutputI2S           i2s2;           //xy=1500.4666748046875,453
AudioOutputUSB           usb1;           //xy=1501.4666748046875,514
AudioConnection          patchCord1(hiHat, hiHatEnvelope);
AudioConnection          patchCord2(kick, 0, drumMixer, 0);
AudioConnection          patchCord3(snare, 0, drumMixer, 1);
AudioConnection          patchCord4(hiHatEnvelope, 0, drumMixer, 2);
AudioConnection          patchCord5(tom, 0, drumMixer, 3);
AudioConnection          patchCord6(i2s1, 0, mixerR, 0);
AudioConnection          patchCord7(i2s1, 0, recordMixer, 0);
AudioConnection          patchCord8(i2s1, 1, mixerL, 0);
AudioConnection          patchCord9(i2s1, 1, recordMixer, 1);
AudioConnection          patchCord10(playSdRaw1, 0, mixerR, 2);
AudioConnection          patchCord11(playSdRaw1, 0, mixerL, 2);
AudioConnection          patchCord12(drumMixer, 0, mixerL, 1);
AudioConnection          patchCord13(drumMixer, 0, mixerR, 1);
AudioConnection          patchCord14(mixerR, 0, usb1, 0);
AudioConnection          patchCord15(mixerR, 0, i2s2, 0);
AudioConnection          patchCord16(mixerL, 0, usb1, 1);
AudioConnection          patchCord17(mixerL, 0, i2s2, 1);
AudioConnection          patchCord18(recordMixer, recordQueue);
// GUItool: end automatically generated code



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
uint32_t recordedSamples = 0;
uint32_t sequenceStartMicros = 0;
int lastStep = -1;
int lastBeat = -1;
int stepNow = 0;

void startRecording();
void stopRecording();
void saveLoopToSD();
void clearLoop();
void updateRecording();
void updateBpm();
void updateSequence(uint32_t nowMicros);
void playDrumStep(uint8_t step);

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
    pinMode(REC_LED, OUTPUT);

    mixerL.gain(0, 0.7f);
    mixerL.gain(1, 0.7f);
    mixerL.gain(2, 0.7f);
    mixerR.gain(0, 0.7f);
    mixerR.gain(1, 0.7f);
    mixerR.gain(2, 0.7f);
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

    tom.frequency(200);
    tom.length(100);
    tom.secondMix(50);
    tom.pitchMod(0.3);

    sdCardReady = SD.begin(SD_CS);
    if (sdCardReady) {
        Serial.println("SD-Karte OK");
    } else {
        Serial.println("SD-Karte nicht gefunden");
    }

    Serial.println("USB_Looper bereit");
}

void loop()
{
  /* if (peakL.available()) {
    Serial.print("I2S L: ");
    Serial.println(peakL.read(), 4);
}

if (peakR.available()) {
    Serial.print("I2S R: ");
    Serial.println(peakR.read(), 4);
} */
    startButton.update();
    recordButton.update();
    clearLoopButton.update();

    uint32_t nowMicros = micros();

    if (startButton.fallingEdge()) {
        sequencePlaying = !sequencePlaying;
        if (sequencePlaying) {
            sequenceStartMicros = nowMicros;
            lastStep = -1;
            lastBeat = -1;
            Serial.println("Sequenz gestartet");
        } else {
            Serial.println("Sequenz gestoppt");
        }
    }

    if (recordButton.fallingEdge()) {
        if (recording) {
            
            stopRecording();
            recordingRequest = false;
            Serial.println("Aufnahme abgebrochen");
        } else {
            recordingRequest = true;
            Serial.println("Record angefordert");
        }
    }
    if(recordingRequest && stepNow == 0) {
        startRecording();
        recordingRequest = false;
    }

    if (clearLoopButton.fallingEdge()) {
        clearLoop();
    }

    updateBpm();
    updateRecording();
    updateSequence(nowMicros);
}

void startRecording()
{
    if (!sdCardReady) {
        Serial.println("Aufnahme nicht möglich: SD-Karte fehlt");
        return;
    }

    recordedSamples = 0;
    loopAvailable = false;
    recording = true;
    recordQueue.begin();
    Serial.println("Aufnahme gestartet (8 Beats)");
}

void stopRecording()
{
    recording = false;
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

void saveLoopToSD()
{
    Serial.println("Speichere LOOP.RAW...");

    if (SD.exists(LOOP_FILE) && !SD.remove(LOOP_FILE)) {
        Serial.println("Fehler: Alte Loop-Datei konnte nicht gelöscht werden");
        return;
    }

    File loopFile = SD.open(LOOP_FILE, FILE_WRITE);
    if (!loopFile) {
        Serial.println("Fehler: LOOP.RAW konnte nicht geöffnet werden");
        return;
    }

    uint32_t bytesToWrite = LOOP_SAMPLES * sizeof(loopBuffer[0]);
    uint32_t bytesWritten = loopFile.write(
        reinterpret_cast<const uint8_t*>(loopBuffer), bytesToWrite);
    loopFile.close();

    if (bytesWritten != bytesToWrite) {
        SD.remove(LOOP_FILE);
        Serial.println("Fehler: Loop wurde nicht vollständig gespeichert");
        return;
    }

    loopAvailable = true;
    playSdRaw1.play(LOOP_FILE);
    Serial.println("Loop gespeichert und gestartet");
}

void clearLoop()
{
    if (recording) {
        stopRecording();
    }

    playSdRaw1.stop();
    loopAvailable = false;

    if (!sdCardReady) {
        Serial.println("Loop kann nicht gelöscht werden: SD-Karte fehlt");
        return;
    }

    if (SD.exists(LOOP_FILE) && !SD.remove(LOOP_FILE)) {
        Serial.println("Fehler: LOOP.RAW konnte nicht gelöscht werden");
        return;
    }

    recordedSamples = 0;
    Serial.println("Loop gelöscht");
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

    if (step != lastStep) {
        lastStep = step;
        playDrumStep(step);
        stepNow = step;

    }

    if (beat != lastBeat) {
        lastBeat = beat;
        if (beat == 0 && loopAvailable) {
            playSdRaw1.play(LOOP_FILE);
        }
    }
}

void playDrumStep(uint8_t step)
{
   int16_t kickPattern[] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0};

    if (kickPattern[step] == 1) {
        kick.play(AudioSampleKick);
    } 

    if (step == 4 || step == 12) {
        snare.play(AudioSampleSnare);
    }

    if (step % 2 == 0) {
        hiHat.play(AudioSampleHihat);
        hiHatEnvelope.noteOn();
    }

    //if (step == 6 || step == 9) {
    //    tom.noteOn();
    //}
}
