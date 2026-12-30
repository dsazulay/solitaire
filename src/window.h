#pragma once

#include "base/types.h"

#include <SDL3/SDL.h>
#include <vulkan/vulkan.h>
#include <glm/vec2.hpp>

class EventQueue;

class Window
{
public:
    auto init(EventQueue* eventQueue) -> void;
    auto terminate() -> void;
    auto createWindow(int width, int height, const char* name) -> void;
    auto shouldClose() const -> bool;
    auto isFocused() const -> bool;
    auto swapBuffers() const -> void;
    auto pollEvents() -> void;
    auto createVulkanSurface(VkInstance instance) -> VkSurfaceKHR;
    auto getRequiredExtensions(u32* extensionsCount) -> const char* const*;
    auto getFramebufferSize() -> glm::ivec2;
    auto getSdlWindow() -> SDL_Window*;

    static glm::vec2 mousePos;

private:
    auto handleCursorPosition(f32 x, f32 y) -> void;
    auto handleMouseButton(u8 button, bool pressed) -> void;
    auto handleKeyPress(SDL_Keycode key) -> void;

    f32 m_lastClickTime{};
    f32 m_dragStartTime{};
    bool m_shouldClose{};
    glm::ivec2 m_windowSize{};
    SDL_Window* m_sdlWindow{};
    EventQueue* m_eventQueue{};
};
