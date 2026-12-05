#pragma once

#include <stdint.h>

uint8_t currentSequenceBeat();
void updateBpm();
void updateSequence(uint32_t nowMicros);
void playDrumStep(uint8_t step);
void updateDrumStyle();
void updateVol();
void playMetronome(uint8_t step);
void updateSyncIn();
void startSequence(uint32_t nowMicros);
void loadCustomPatterns();
void syncPulseIsr();
