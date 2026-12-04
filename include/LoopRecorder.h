#pragma once

#include <stdint.h>

void startRecording(uint8_t startBeat);
void stopRecording();
void saveLoopToSD();
void clearLastLoop(bool startPreviousLoop = true);
void clearAllLoops();
void updateRecording();
