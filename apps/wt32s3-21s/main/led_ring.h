#pragma once

#include "esp_err.h"

esp_err_t ledRingInit(void);
void ledRingPulsePress(void);
void ledRingStepHue(int delta);
