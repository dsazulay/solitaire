#include "timer.h"

#include <SDL3/SDL_timer.h>

float Timer::time = 0.0f;
float Timer::systemTime;
float Timer::deltaTime;
float Timer::lastFrame;

namespace
{
    auto getTimeSeconds() -> float
    {
        return static_cast<float>(static_cast<double>(SDL_GetTicksNS()) * 1e-9);
    }
}

auto Timer::update() -> void
{
    systemTime = getTimeSeconds();
    deltaTime = systemTime - lastFrame;
    lastFrame = systemTime;
    time += deltaTime;
}

auto Timer::halt() -> void
{
    systemTime = getTimeSeconds();
    deltaTime = systemTime - lastFrame;
    lastFrame = systemTime;
}
