#include "solitaire.h"

#include <thread>
#include <chrono>

#include "graphics/particle.h"
#include "timer.h"
#include "event.h"
#include "base/random.h"


auto Solitaire::run() -> void
{
    init();
    mainLoop();
    terminate();
}

auto Solitaire::init() -> void
{
    constexpr i32 defaultWindowWidth = 1280;
    constexpr i32 defaultWindowHeight = 720;
    constexpr f64 fps = 60.0;
    constexpr f64 idleFps = 5.0;

    m_appConfig.windowName = "Solitaire";
    m_appConfig.windowWidth = defaultWindowWidth;
    m_appConfig.windowHeight = defaultWindowHeight;
    m_appConfig.fps = fps;
    m_appConfig.idleFps = idleFps;

    Random::init();

    m_window.init(&m_eventQueue);
    m_window.createWindow(
        m_appConfig.windowWidth,
        m_appConfig.windowHeight,
        m_appConfig.windowName.c_str()
    );


    u32 extensionsCount;
    const char* const* extensions = m_window.getRequiredExtensions(&extensionsCount);
    m_vulkanEngine.init(extensionsCount, extensions);

    VkSurfaceKHR surface = m_window.createVulkanSurface(m_vulkanEngine.instance());
    glm::ivec2 framebufferSize = m_window.getFramebufferSize();
    m_vulkanEngine.setSurfaceAndWindowSize(surface, framebufferSize.x, framebufferSize.y);
    m_vulkanEngine.createSwapchain();
    m_vulkanEngine.createSyncObjects();

    m_vulkanRenderer.init(&m_vulkanEngine);

    m_uiRenderer.init(&m_window, m_vulkanEngine.getVulkanPointers(), &m_eventQueue);

    // Game init
    m_freecell.init(&m_animationEngine, &m_eventQueue);
    m_scoundrel.init(&m_animationEngine);
    m_uiRenderer.setPlayerAndMatchData(m_freecell.playerData(), m_freecell.matchData());
    m_activeGame = &m_freecell;

    // VSync not working on macos ventura
    //glfwSwapInterval(1); // Enable vsync
}

auto Solitaire::terminate() -> void
{
    m_vulkanEngine.waitDevice();
    m_uiRenderer.terminate();
    m_vulkanRenderer.terminate();
    m_vulkanEngine.terminate();
    m_window.terminate();
}

auto Solitaire::mainLoop() -> void
{
    const double frameMs = 1000.0 / m_appConfig.fps;
    const double frameIdleMs = 1000.0 / m_appConfig.idleFps;
    const std::chrono::duration<double, std::milli> frameTime(frameMs);
    const std::chrono::duration<double, std::milli> idleFrameTime(frameIdleMs);

    while (!m_window.shouldClose())
    {
        auto startTime = std::chrono::steady_clock::now();
        auto targetFps = startTime + frameTime;
        if (!m_window.isFocused())
        {
            targetFps = startTime + idleFrameTime;

            Timer::halt();
            m_window.pollEvents();
            m_eventQueue.clear();

            std::this_thread::sleep_until(targetFps);

            continue;
        }

        m_window.pollEvents();
        processEvents();
        Timer::update();

        visitGame([](auto* g) { g->update(); });
        processEvents();
        m_animationEngine.update();
        for (ParticleSystem& p : m_ps)
        {
            p.update();
        }

        m_uiRenderer.render();
        processEvents();
        m_vulkanRenderer.render(
            visitGame([](auto* g) { return g->cards(); }),
            visitGame([](auto* g) { return g->cardBgs(); }),
            m_ps,
            RenderMode::Shaded
            //(RenderMode) m_uiRenderer->renderMode());
        );

        m_window.swapBuffers();
        std::this_thread::sleep_until(targetFps);
    }
}

auto Solitaire::sleepToTargetFps(std::chrono::time_point<std::chrono::steady_clock> startTime,
        std::chrono::duration<double, std::milli> frameTime) -> void
{
    std::chrono::duration<double, std::milli> diff{};
    do {
        diff = std::chrono::steady_clock::now() - startTime;
    } while (diff.count() <= frameTime.count());
}

namespace
{
    template<class... Ts>
    struct Overloaded : Ts... { using Ts::operator()...; };
}

auto Solitaire::processEvents() -> void
{
    while (auto event = m_eventQueue.pop())
    {
        std::visit(Overloaded{
            [this](const KeyPressEvent& e)    { onKeyboardPress(e.key); },
            [this](const DragStartEvent& e)   { visitGame([&](auto* g) { g->handleClick(e.x, e.y, true, true); }); },
            [this](const DragEndEvent& e)     { visitGame([&](auto* g) { g->handleClick(e.x, e.y, true, false); }); },
            [this](const DoubleClickEvent& e) { visitGame([&](auto* g) { g->handleDoubleClick(e.x, e.y); }); },
            [this](const NewGameEvent&)       { visitGame([](auto* g) { g->handleNewGame(); }); },
            [this](const RestartEvent&)
            {
                visitGame([](auto* g)
                {
                    if constexpr (requires { g->handleRestart(); }) g->handleRestart();
                });
            },
            [this](const PauseEvent&)
            {
                visitGame([](auto* g)
                {
                    if constexpr (requires { g->handlePause(); }) g->handlePause();
                });
            },
            [this](const UndoEvent&)
            {
                visitGame([](auto* g)
                {
                    if constexpr (requires { g->handleUndo(); }) g->handleUndo();
                });
            },
            [this](const RedoEvent&)
            {
                visitGame([](auto* g)
                {
                    if constexpr (requires { g->handleRedo(); }) g->handleRedo();
                });
            },
            [this](const PrintCardsEvent&)
            {
                visitGame([](auto* g)
                {
                    if constexpr (requires { g->handlePrintCards(); }) g->handlePrintCards();
                });
            },
            [this](const GameWinEvent&)            { onGameWin(); },
            [this](const RecompileShadersEvent&)   { m_vulkanRenderer.reloadShaders(); },
            [this](const RestartParticlesEvent&)
            {
                for (ParticleSystem& ps : m_ps)
                {
                    ps.start();
                }
            },
        }, *event);
    }
}

auto Solitaire::onKeyboardPress(KeyCode keyCode) -> void
{
    switch (keyCode)
    {
        case KeyCode::U:
            visitGame([](auto* g)
            {
                if constexpr (requires { g->handleUndo(); }) g->handleUndo();
            });
            break;
        case KeyCode::R:
            visitGame([](auto* g)
            {
                if constexpr (requires { g->handleRedo(); }) g->handleRedo();
            });
            break;
        case KeyCode::E:
            visitGame([](auto* g)
            {
                if constexpr (requires { g->handleRestart(); }) g->handleRestart();
            });
            break;
        case KeyCode::N:
            visitGame([](auto* g) { g->handleNewGame(); });
            break;
        case KeyCode::P:
            visitGame([](auto* g)
            {
                if constexpr (requires { g->handlePause(); }) g->handlePause();
            });
            break;
        case KeyCode::S:
            m_uiRenderer.toggleStatsWindow();
            break;
        case KeyCode::D:
            m_uiRenderer.toggleDebugWindow();
            break;
        case KeyCode::C:
            m_vulkanRenderer.reloadShaders();
            break;
        case KeyCode::G:
            if (std::holds_alternative<Freecell*>(m_activeGame))
            {
                m_activeGame = &m_scoundrel;
            }
            else
            {
                m_activeGame = &m_freecell;
            }
            m_eventQueue.clear();
            visitGame([](auto* g) { g->handleNewGame(); });
            break;
        default:
    }
}

auto Solitaire::onGameWin() -> void
{
    // TODO: Update particle position
    m_ps.push_back(ParticleSystem());
    m_ps.back().init({ .amount = 100, .spawnRate = 0 });
    m_uiRenderer.showWonWindow();
}

