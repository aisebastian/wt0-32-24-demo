#pragma once

#include "esp_err.h"

typedef void (*ButtonCallback)(int level, void *ctx);

esp_err_t buttonInit(ButtonCallback callback, void *ctx);
