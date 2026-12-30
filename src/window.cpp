#include "window.h"

#include <SDL3/SDL_vulkan.h>
#include <imgui_impl_sdl3.h>

#include "event.h"
#include "keycodes.h"
#include "base/logger.h"

constexpr f32 DOUBLE_CLICK_MIN_TIME = 0.05f;
constexpr f32 DOUBLE_CLICK_MAX_TIME = 0.2f;
glm::vec2 Window::mousePos{};

namespace
{
    auto getTimeSeconds() -> f32
    {
        return static_cast<f32>(static_cast<f64>(SDL_GetTicksNS()) * 1e-9);
    }
}

auto Window::init(EventQueue* eventQueue) -> void
{
    m_eventQueue = eventQueue;
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        logger::logError("Failed to initialize SDL: {}", SDL_GetError());
    }
}

auto Window::terminate() -> void
{
    if (m_sdlWindow != nullptr)
    {
        SDL_DestroyWindow(m_sdlWindow);
        m_sdlWindow = nullptr;
    }
    SDL_Quit();
}

auto Window::createWindow(i32 width, i32 height, const char* name) -> void
{
    m_windowSize = { width, height };
    m_sdlWindow = SDL_CreateWindow(name, width, height, SDL_WINDOW_VULKAN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (m_sdlWindow == nullptr)
    {
        logger::logError("Failed to create SDL window: {}", SDL_GetError());
        return;
    }
}

auto Window::shouldClose() const -> bool
{
    return m_shouldClose;
}

auto Window::isFocused() const -> bool
{
    return m_sdlWindow != nullptr && (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_INPUT_FOCUS) != 0;
}

auto Window::swapBuffers() const -> void
{
    // Unused for Vulkan; presentation is handled by VulkanEngine
}

auto Window::pollEvents() -> void
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);

        switch (event.type)
        {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                m_shouldClose = true;
                break;
            case SDL_EVENT_MOUSE_MOTION:
                handleCursorPosition(event.motion.x, event.motion.y);
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                handleMouseButton(event.button.button, true);
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
                handleMouseButton(event.button.button, false);
                break;
            case SDL_EVENT_KEY_DOWN:
                if (!event.key.repeat)
                {
                    handleKeyPress(event.key.key);
                }
                break;
            default:
                break;
        }
    }
}

auto Window::createVulkanSurface(VkInstance instance) -> VkSurfaceKHR
{
    VkSurfaceKHR surface{};
    if (!SDL_Vulkan_CreateSurface(m_sdlWindow, instance, nullptr, &surface))
    {
        logger::logError("Failed to create Vulkan surface: {}", SDL_GetError());
    }

    return surface;
}

auto Window::getRequiredExtensions(u32* extensionsCount) -> const char* const*
{
    return SDL_Vulkan_GetInstanceExtensions(extensionsCount);
}

auto Window::getFramebufferSize() -> glm::ivec2
{
    glm::ivec2 size{};
    SDL_GetWindowSizeInPixels(m_sdlWindow, &size.x, &size.y);
    return size;
}

auto Window::getSdlWindow() -> SDL_Window*
{
    return m_sdlWindow;
}

auto Window::handleCursorPosition(f32 x, f32 y) -> void
{
    // Invert y position so that 0 is on the bottom
    mousePos = { x, static_cast<f32>(m_windowSize.y) - y };
}

auto Window::handleMouseButton(u8 button, bool pressed) -> void
{
    if (button == SDL_BUTTON_LEFT && pressed)
    {
        m_dragStartTime = getTimeSeconds();

        m_eventQueue->push(DragStartEvent{ mousePos.x, mousePos.y });
    }
    else if (button == SDL_BUTTON_LEFT && !pressed)
    {
        m_eventQueue->push(DragEndEvent{ mousePos.x, mousePos.y });

        f32 clickTime = getTimeSeconds();
        f32 timeDiff = clickTime - m_lastClickTime;
        m_lastClickTime = clickTime;

        if (timeDiff > DOUBLE_CLICK_MIN_TIME && timeDiff < DOUBLE_CLICK_MAX_TIME)
        {
            m_eventQueue->push(DoubleClickEvent{ mousePos.x, mousePos.y });
            return;
        }
    }
}

auto Window::handleKeyPress(SDL_Keycode key) -> void
{
    if (key == SDLK_ESCAPE)
    {
        m_shouldClose = true;
    }
    else
    {
        m_eventQueue->push(KeyPressEvent{ static_cast<KeyCode>(key) });
    }
}

