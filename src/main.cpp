#include <Arduino.h>
#include <Audio.h>
#include <Bounce.h>
#include <SD.h>
#include "AudioSampleKick.h"  
#include "AudioSampleSnare.h"  
#include "AudioSampleHihat.h"  
#include <LiquidCrystal.h>



const uint8_t START_BUTTON_PIN = 30;
const uint8_t RECORD_BUTTON_PIN = 31;
const uint8_t CLEAR_LOOP_BUTTON_PIN = 32;
const uint8_t SD_CS = BUILTIN_SDCARD;
const uint32_t BUTTON_DEBOUNCE_MS = 25;
const uint8_t REC_LED = 39;
const uint8_t BPM_POT_PIN = 38;
const uint8_t DRUM_STYLE_POT_PIN = 40;
const uint8_t SYNC_IN_PIN = 33;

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
const uint32_t BEATS_PER_LOOP = 8;
const uint32_t SAMPLES_PER_BEAT = SAMPLE_RATE * 60 / 120;
const uint32_t LOOP_SAMPLES = SAMPLES_PER_BEAT * BEATS_PER_LOOP;
const char LOOP_FILE[] = "LOOP1.RAW";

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
AudioPlayMemory          hiHat;          //xy=842,1021
AudioSynthWaveform       waveform;       //xy=844,645
AudioPlayMemory          kick;           //xy=970,914
AudioPlayMemory          snare;          //xy=972,965
AudioEffectEnvelope      hiHatEnvelope;  //xy=983,1017
AudioSynthSimpleDrum     tom;            //xy=986,1071
AudioEffectEnvelope      MetronomeEnvelope; //xy=1068,646
AudioInputI2S            i2s1;           //xy=1140,812
AudioPlaySdRaw           playSdRaw1;     //xy=1182,888
AudioMixer4              drumMixer;      //xy=1190,971
AudioMixer4              mixerR;         //xy=1391,782
AudioMixer4              mixerL;         //xy=1397,884
AudioMixer4              recordMixer;    //xy=1416,984
AudioRecordQueue         recordQueue;    //xy=1582,979
AudioOutputI2S           i2s2;           //xy=1603,764
AudioOutputUSB           usb1;           //xy=1604,825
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
AudioConnection          patchCord18(mixerR, 0, usb1, 0);
AudioConnection          patchCord19(mixerR, 0, i2s2, 0);
AudioConnection          patchCord20(mixerL, 0, usb1, 1);
AudioConnection          patchCord21(mixerL, 0, i2s2, 1);
AudioConnection          patchCord22(recordMixer, recordQueue);
AudioControlSGTL5000     sgtl5000_1;     //xy=905,824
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
void updateDrumStyle();
void playMetronome(uint8_t step);
void updateDisplay(uint8_t genreIndex);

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
    digitalWrite(REC_LED, LOW);
    pinMode(SYNC_IN_PIN, INPUT_PULLDOWN);

    lcd.begin(20, 4);
    lcd.clear();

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
            stopRecording();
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
    updateDrumStyle();
    updateDisplay(selectedDrumStyle);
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
    Serial.println("Speichere LOOP1.RAW...");

    if (SD.exists(LOOP_FILE) && !SD.remove(LOOP_FILE)) {
        Serial.println("Fehler: Alte Loop-Datei konnte nicht gelöscht werden");
        return;
    }


        File loopFile = SD.open(LOOP_FILE, FILE_WRITE);
        if (!loopFile) {
            Serial.println("Fehler: LOOP1.RAW konnte nicht geöffnet werden");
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
    Serial.println("Loop 1 gespeichert und gestartet");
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
        playMetronome(step);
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

    digitalWrite(REC_LED, recording && recVisible ? HIGH : LOW);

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

void playMetronome(uint8_t step)
{
    if(step % 4 == 0) {
        waveform.frequency(1500);
        MetronomeEnvelope.decay(45);
        waveform.amplitude(0.75f);
    } else {
        waveform.frequency(1000);
        MetronomeEnvelope.decay(35);
        waveform.amplitude(0.45f);
    }
    MetronomeEnvelope.noteOn();
    MetronomeEnvelope.noteOff();
}