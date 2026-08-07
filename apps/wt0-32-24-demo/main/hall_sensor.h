#pragma once

#include "esp_err.h"

#include <stdint.h>

typedef void (*HallSensorCallback)(int delta, void *ctx);

esp_err_t hallSensorInit(HallSensorCallback callback, void *ctx);
