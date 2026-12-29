#pragma once

#include "graphics/vulkan_engine.h"
#include "window.h"
#include "base/types.h"
#include "event.h"
#include "keycodes.h"
#include "graphics/vulkan_renderer.h"
#include "ui_renderer.h"
#include "animation/animation_engine.h"
#include "freecell/freecell.h"
#include "scoundrel/scoundrel.h"

#include <concepts>
#include <string>
#include <utility>
#include <variant>

template<typename T>
concept CardGame = requires(T& g, double x, double y, bool b)
{
    { g.update() } -> std::same_as<void>;
    { g.cards() } -> std::same_as<std::span<CardEntity*>>;
    { g.cardBgs() } -> std::same_as<std::span<CardBg>>;
    { g.handleClick(x, y, b, b) } -> std::same_as<void>;
    { g.handleDoubleClick(x, y) } -> std::same_as<void>;
    { g.handleNewGame() } -> std::same_as<void>;
};

static_assert(CardGame<Freecell>);
static_assert(CardGame<Scoundrel>);

using ActiveGame = std::variant<Freecell*, Scoundrel*>;

struct AppConfig
{
    std::string windowName;
    i32 windowWidth{};
    i32 windowHeight{};
    f64 fps{};
    f64 idleFps{};
};

class Solitaire
{
public:
    auto run() -> void;

private:
    auto init() -> void;
    auto terminate() -> void;
    auto mainLoop() -> void;

    auto processEvents() -> void;
    auto onKeyboardPress(KeyCode e) -> void;
    auto onGameWin() -> void;

    template<typename Fn>
    auto visitGame(Fn&& fn) -> decltype(auto)
    {
        return std::visit(std::forward<Fn>(fn), m_activeGame);
    }

    auto sleepToTargetFps(
            std::chrono::time_point<std::chrono::steady_clock> startTime,
            std::chrono::duration<double, std::milli> frameTime
    ) -> void;

    AppConfig m_appConfig;
    EventQueue m_eventQueue;
    Window m_window;
    VulkanEngine m_vulkanEngine;
    VulkanRenderer m_vulkanRenderer;
    UiRenderer m_uiRenderer;
    AnimationEngine m_animationEngine;
    Freecell m_freecell;
    Scoundrel m_scoundrel;

    ActiveGame m_activeGame{ &m_freecell };

    std::vector<ParticleSystem> m_ps;
};

