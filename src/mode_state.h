#pragma once
#include "modes.h"
namespace modes {
// All fields are protected by device.mutex. Only the renderer touches the TFT.
struct State {
    Options opts;
    PixelStyle style = Classic; // Keep the existing Options blob backward compatible.
    Forecast weather;
    WeatherState weatherState = NoCity;
    bool refresh = true;
    bool workerReady = false;
    uint32_t revision = 0;
    uint32_t generation = 0;
};
extern State state;
WeatherState weatherStatus();
void weatherTask(void*);
} // namespace modes
