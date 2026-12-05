#include "LooperState.h"
#include "Utilities.h"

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
    static uint8_t displayedVolume = UINT8_MAX;
    static uint8_t displayedGenre = UINT8_MAX;
    static uint8_t displayedRecording = UINT8_MAX;
    static int displayedBeat = -2;
    static bool recVisible = true;
    static bool displayedRecVisible = false;

    const uint32_t now = millis();

    if (genreIndex >= DRUM_STYLE_COUNT) {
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

    if (displayedBpm != bpm || displayedVolume != mainVolumePercent) {
        char line[21];
        snprintf(line, sizeof(line), "BPM:%lu      VOL:%u%%",
                 static_cast<unsigned long>(bpm),
                 static_cast<unsigned int>(mainVolumePercent));
        writeDisplayLine(0, line);
        displayedBpm = bpm;
        displayedVolume = mainVolumePercent;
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

    const int currentBeat = sequencePlaying
        ? static_cast<int>(
            ((micros() - sequenceStartMicros) / (60000000UL / bpm)) %
            BEATS_PER_LOOP
        )
        : -1;
    if (displayedBeat != currentBeat) {
        char progress[BEATS_PER_LOOP + 1];
        for (uint8_t i = 0; i < BEATS_PER_LOOP; ++i) {
            progress[i] = sequencePlaying && i <= currentBeat ? '#' : '-';
        }
        progress[BEATS_PER_LOOP] = '\0';

        char line[21];
        if (sequencePlaying) {
            snprintf(line, sizeof(line), "SEQ  %u/%lu [%s]",
                     static_cast<unsigned int>(currentBeat + 1),
                     static_cast<unsigned long>(BEATS_PER_LOOP), progress);
        } else {
            snprintf(line, sizeof(line), "SEQ  --/%lu [%s]",
                     static_cast<unsigned long>(BEATS_PER_LOOP), progress);
        }
        writeDisplayLine(3, line);
        displayedBeat = currentBeat;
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
