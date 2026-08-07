#include "demo_state.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace
{
    SemaphoreHandle_t stateMutex = nullptr;
    DemoUiCallback uiCallback = nullptr;
    void *uiCallbackCtx = nullptr;

    int hallCounter = 0;
    int lastHallDelta = 0;
    int buttonLevel = 0;
    uint32_t buttonPressCount = 0;

    volatile bool uiRefreshPending = false;
}

void demoStateInit(void)
{
    stateMutex = xSemaphoreCreateMutex();
}

void demoStateRegisterUiCallback(DemoUiCallback callback, void *ctx)
{
    uiCallback = callback;
    uiCallbackCtx = ctx;
}

static void requestUiRefresh(void)
{
    uiRefreshPending = true;
}

void demoStateProcessPending(void)
{
    if (!uiRefreshPending)
    {
        return;
    }

    uiRefreshPending = false;
    if (uiCallback != nullptr)
    {
        uiCallback(uiCallbackCtx);
    }
}

int demoStateGetHallCounter(void)
{
    int value = 0;
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE)
    {
        value = hallCounter;
        xSemaphoreGive(stateMutex);
    }
    return value;
}

int demoStateGetLastHallDelta(void)
{
    int value = 0;
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE)
    {
        value = lastHallDelta;
        xSemaphoreGive(stateMutex);
    }
    return value;
}

int demoStateGetButtonLevel(void)
{
    int value = 0;
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE)
    {
        value = buttonLevel;
        xSemaphoreGive(stateMutex);
    }
    return value;
}

uint32_t demoStateGetButtonPressCount(void)
{
    uint32_t value = 0;
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE)
    {
        value = buttonPressCount;
        xSemaphoreGive(stateMutex);
    }
    return value;
}

void demoStateAddHallDelta(int delta)
{
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE)
    {
        hallCounter += delta;
        lastHallDelta = delta;
        xSemaphoreGive(stateMutex);
    }
    requestUiRefresh();
}

void demoStateSetButtonLevel(int level)
{
    if (xSemaphoreTake(stateMutex, portMAX_DELAY) == pdTRUE)
    {
        if (level == 1 && buttonLevel == 0)
        {
            buttonPressCount++;
        }
        buttonLevel = level;
        xSemaphoreGive(stateMutex);
    }
    requestUiRefresh();
}
