#pragma once
#include "modes.h"
#include "rhythm.h"
namespace modes {
// All fields are protected by device.mutex. Only the renderer touches the TFT.
struct State {
    Options opts;
    PixelStyle style = Classic; // Keep the existing Options blob backward compatible.
    Cast pack = Auto;
    uint8_t fahrenheit = 0, metric = 0, showStamp = 1;
    rhythm::Schedule night;
    uint8_t date = 0, daypart = 1;
    int slot = -1;
    desk::Pomodoro timer;
    desk::Pc pc;
    desk::Counter counter;
    uint32_t counterValue = 0, counterStamp = 0, counterGeneration = 0;
    DataState counterState = Loading;
    bool refreshCounter = true;
    Forecast weather;
    DataState weatherState = Unconfigured;
    bool refresh = true;
    bool workerReady = false;
    uint32_t revision = 0;
    uint32_t generation = 0;
};
extern State state;
DataState weatherStatus();
DataState counterStatus();
void dataTask(void*);
} // namespace modes
