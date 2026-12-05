#pragma once

#include <Arduino.h>
#include <Audio.h>
#include <EEPROM.h>
#include <LiquidCrystal.h>
#include <SD.h>

constexpr uint8_t START_BUTTON_PIN = 30;
constexpr uint8_t RECORD_BUTTON_PIN = 31;
constexpr uint8_t CLEAR_LOOP_BUTTON_PIN = 32;
constexpr uint8_t SD_CS = BUILTIN_SDCARD;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 25;
constexpr uint32_t CLEAR_LOOP_LONG_PRESS_MS = 1500;
constexpr uint32_t REC_LED_PULSE_US = 80000;
constexpr uint8_t REC_LED = 33;
constexpr uint8_t BPM_POT_PIN = 38;
constexpr uint8_t DRUM_STYLE_POT_PIN = 40;
constexpr uint8_t MAIN_VOL_PIN = 39;
constexpr uint8_t SYNC_IN_PIN = 34; // Soll der Volume Button werden -- MainMixer Volume
constexpr uint8_t DRUM_VOL_PIN = 41;

constexpr uint8_t LCD_RS = 24;
constexpr uint8_t LCD_ENABLE = 25;
constexpr uint8_t LCD_D4 = 26;
constexpr uint8_t LCD_D5 = 27;
constexpr uint8_t LCD_D6 = 28;
constexpr uint8_t LCD_D7 = 29;

constexpr uint32_t SAMPLE_RATE = 44100;
constexpr uint32_t MIN_BPM = 80;
constexpr uint32_t MAX_BPM = 180;
constexpr uint32_t BPM_DEADBAND = 2;
constexpr uint32_t MIN_SYNC_BPM = 80;
constexpr uint32_t MAX_SYNC_BPM = 180;
constexpr uint32_t MIN_SYNC_INTERVAL_US =
    60000000UL / MAX_SYNC_BPM;
constexpr uint32_t MAX_SYNC_INTERVAL_US =
    60000000UL / MIN_SYNC_BPM;
constexpr uint32_t BEATS_PER_LOOP = 8;
constexpr uint8_t BUILTIN_PATTERN_COUNT = 5;
constexpr uint8_t CUSTOM_PATTERN_COUNT = 3;
constexpr uint8_t DRUM_PATTERN_COUNT =
    BUILTIN_PATTERN_COUNT + CUSTOM_PATTERN_COUNT;
constexpr uint8_t DRUM_STYLE_COUNT = DRUM_PATTERN_COUNT + 1;

constexpr uint32_t LOOP_SECONDS = 7;
constexpr uint32_t LOOP_SAMPLES = SAMPLE_RATE * LOOP_SECONDS;
constexpr uint32_t LOOP_RAM1_SAMPLES = LOOP_SAMPLES / 2;
constexpr uint32_t LOOP_RAM2_SAMPLES = LOOP_SAMPLES - LOOP_RAM1_SAMPLES;
constexpr uint8_t LOOP_FILE_COUNT = 4;
constexpr uint8_t LOOP_HISTORY_MAGIC = 0x4C;
constexpr int LOOP_HISTORY_EEPROM_ADDRESS = 0;
constexpr uint8_t INVALID_LOOP_SLOT = 0xFF;

extern const char LOOP_FILE[];
extern const char LOOP_FILE2[];
extern const char LOOP_FILE3[];
extern const char LOOP_FILE4[];
extern const char* const LOOP_FILES[LOOP_FILE_COUNT];

extern uint8_t KICK_PATTERNS[DRUM_PATTERN_COUNT][16];
extern uint8_t SNARE_PATTERNS[DRUM_PATTERN_COUNT][16];
extern uint8_t HIHAT_PATTERNS[DRUM_PATTERN_COUNT][16];
extern const char* const DRUM_STYLE_NAMES[DRUM_STYLE_COUNT];

extern AudioPlayMemory hiHat;
extern AudioPlayMemory kick;
extern AudioPlayMemory snare;
extern AudioSynthWaveform waveform;
extern AudioEffectEnvelope hiHatEnvelope;
extern AudioEffectEnvelope MetronomeEnvelope;
extern AudioPlaySdRaw playSdRaw1;
extern AudioMixer4 drumMixer;
extern AudioMixer4 mixerL;
extern AudioMixer4 mixerR;
extern AudioRecordQueue recordQueue;
extern LiquidCrystal lcd;

extern uint32_t bpm;
extern uint32_t pendingBpm;
extern uint8_t selectedDrumStyle;
extern uint8_t mainVolumePercent;

extern bool sdCardReady;
extern bool sequencePlaying;
extern bool recording;
extern bool loopAvailable;
extern bool recordingRequest;
extern bool countInStarted;
extern bool clearLoopPending;
extern uint8_t countInElapsedBeats;
extern const char* currentLoopFile;
extern uint8_t loopHistory[LOOP_FILE_COUNT];
extern uint8_t loopHistoryCount;
extern uint8_t loopStartBeat;
extern uint32_t clearLoopPressedAtMillis;
extern bool clearLoopLongPressHandled;
extern bool externalSyncActive;
extern bool recLedOn;
extern uint32_t nextRecLedBeatMicros;
extern uint32_t recLedPulseEndMicros;
extern uint32_t sequenceStartMicros;
extern int lastStep;
extern int lastBeat;
