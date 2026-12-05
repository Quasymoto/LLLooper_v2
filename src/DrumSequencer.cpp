#include "LooperState.h"
#include "DrumSequencer.h"
#include "LoopRecorder.h"
#include "Utilities.h"
#include "AudioSampleKick.h"
#include "AudioSampleSnare.h"
#include "AudioSampleHihat.h"

volatile uint32_t pendingSyncPulseMicros = 0;
volatile bool syncPulsePending = false;
static uint32_t lastSyncPulseMicros = 0;
static uint32_t lastExternalSyncMicros = 0;
bool externalSyncActive = false;

uint8_t KICK_PATTERNS[DRUM_PATTERN_COUNT][16] = {
    {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}, // Rock
    {1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 0}, // Pop
    {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0}, // Hip-hop
    {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0}, // Jazz
    {1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0}  // Blues
};
uint8_t SNARE_PATTERNS[DRUM_PATTERN_COUNT][16] = {
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, // Rock
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, // Pop
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, // Hip-hop
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0}, // Jazz
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}  // Blues
};
uint8_t HIHAT_PATTERNS[DRUM_PATTERN_COUNT][16] = {
    {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0}, // Rock
    {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0}, // Pop
    {1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1}, // Hip-hop
    {1, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 1}, // Jazz
    {1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1}  // Blues
};
const char* const DRUM_STYLE_NAMES[DRUM_STYLE_COUNT] = {
    "OFF", "Rock", "Pop", "Hip-hop", "Jazz", "Blues",
    "Custom 1", "Custom 2", "Custom 3"
};
const char* const CUSTOM_PATTERN_FILES[CUSTOM_PATTERN_COUNT] = {
    "CUSTOM1.TXT", "CUSTOM2.TXT", "CUSTOM3.TXT"
};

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

                pendingBpm = newBpm;
                if (!recording) {
                    const uint32_t oldBeatDuration =
                        60000000UL / bpm;
                    const uint32_t newBeatDuration =
                        60000000UL / newBpm;
                    const uint64_t oldBarDuration =
                        static_cast<uint64_t>(oldBeatDuration) *
                        BEATS_PER_LOOP;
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
                }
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
    const uint32_t newBpm = map(potValue, 1023, 0, MIN_BPM, MAX_BPM);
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

    if (step != lastStep && pendingBpm != bpm && !recording) {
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

    const uint32_t potValue = 1023 - potTotal / 8;
    constexpr uint32_t OFF_THRESHOLD = 48;
    uint8_t newStyle = 0;

    if (potValue > OFF_THRESHOLD) {
        newStyle = 1 + ((potValue - OFF_THRESHOLD) * DRUM_PATTERN_COUNT) /
                           (1024UL - OFF_THRESHOLD);
        if (newStyle > DRUM_PATTERN_COUNT) {
            newStyle = DRUM_PATTERN_COUNT;
        }
    }

    if (newStyle != selectedDrumStyle) {
        selectedDrumStyle = newStyle;
        Serial.print("Drum-Style: ");
        Serial.println(DRUM_STYLE_NAMES[selectedDrumStyle]);
    }
}

void updateVol()
{
    uint32_t potTotal = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        potTotal += analogRead(MAIN_VOL_PIN);
    }

    const uint32_t potValue = potTotal / 8;
    const int mainVol = map(potValue, 1023, 0, 0, 100);
    mainVolumePercent = static_cast<uint8_t>(mainVol);

    static int lastMainVol = -1;
    if (mainVol == lastMainVol) {
        return;
    }

    const float gain = mainVol / 100.0f;
    mixerL.gain(0, gain);
    mixerL.gain(1, gain);
    mixerL.gain(2, gain);
    mixerL.gain(3, gain);
    mixerR.gain(0, gain);
    mixerR.gain(1, gain);
    mixerR.gain(2, gain);
    mixerR.gain(3, gain);
    lastMainVol = mainVol;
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

void syncPulseIsr()
{
    pendingSyncPulseMicros = micros();
    syncPulsePending = true;
}

static bool loadCustomPattern(uint8_t customIndex)
{
    File patternFile = SD.open(CUSTOM_PATTERN_FILES[customIndex]);
    if (!patternFile) {
        Serial.print("Drum-Pattern fehlt: ");
        Serial.println(CUSTOM_PATTERN_FILES[customIndex]);
        return false;
    }

    uint8_t data[3][16] = {};
    uint8_t bitCount = 0;
    bool valid = true;
    while (patternFile.available()) {
        const int value = patternFile.read();
        if (value == ' ' || value == '\t' || value == '\r' || value == '\n') {
            continue;
        }
        if ((value != '0' && value != '1') || bitCount >= 48) {
            valid = false;
            break;
        }

        data[bitCount / 16][bitCount % 16] = value - '0';
        ++bitCount;
    }
    patternFile.close();

    if (!valid || bitCount != 48) {
        Serial.print("Drum-Pattern braucht 3 Zeilen mit je 16 Bits: ");
        Serial.println(CUSTOM_PATTERN_FILES[customIndex]);
        return false;
    }

    const uint8_t patternIndex = BUILTIN_PATTERN_COUNT + customIndex;
    for (uint8_t step = 0; step < 16; ++step) {
        KICK_PATTERNS[patternIndex][step] = data[0][step];
        SNARE_PATTERNS[patternIndex][step] = data[1][step];
        HIHAT_PATTERNS[patternIndex][step] = data[2][step];
    }

    Serial.print("Drum-Pattern geladen: ");
    Serial.println(CUSTOM_PATTERN_FILES[customIndex]);
    return true;
}

void loadCustomPatterns()
{
    for (uint8_t i = 0; i < CUSTOM_PATTERN_COUNT; ++i) {
        loadCustomPattern(i);
    }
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
