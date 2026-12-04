#pragma once

#include <stdint.h>

void loadLoopHistory();
void persistLoopHistory();
void forgetLoopSlot(uint8_t slot);
void rememberLoopSlot(uint8_t slot);
void updateDisplay(uint8_t genreIndex);
void updateRecordLed();
void updateDrumVol();
