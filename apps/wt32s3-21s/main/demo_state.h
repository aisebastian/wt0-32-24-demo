#pragma once

#include <stdint.h>

typedef void (*DemoUiCallback)(void *ctx);

void demoStateInit(void);
void demoStateRegisterUiCallback(DemoUiCallback callback, void *ctx);

int demoStateGetHallCounter(void);
int demoStateGetLastHallDelta(void);
int demoStateGetButtonLevel(void);
uint32_t demoStateGetButtonPressCount(void);

void demoStateAddHallDelta(int delta);
void demoStateSetButtonLevel(int level);

void demoStateProcessPending(void);
