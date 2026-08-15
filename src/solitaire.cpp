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

    m_window.init();
    m_window.createWindow(
        m_appConfig.windowWidth,
        m_appConfig.windowHeight,
        m_appConfig.windowName.c_str()
    );


    u32 extensionsCount;
    const char** extensions = m_window.getRequiredExtensions(&extensionsCount);
    m_vulkanEngine.init(extensionsCount, extensions);

    VkSurfaceKHR surface = m_window.createVulkanSurface(m_vulkanEngine.instance());
    glm::ivec2 framebufferSize = m_window.getFramebufferSize();
    m_vulkanEngine.setSurfaceAndWindowSize(surface, framebufferSize.x, framebufferSize.y);
    m_vulkanEngine.createSwapchain();
    m_vulkanEngine.createSyncObjects();

    m_vulkanRenderer.init(&m_vulkanEngine);

    m_uiRenderer.init(&m_window, m_vulkanEngine.getVulkanPointers());

    // Game init
    m_freecell.init(&m_animationEngine);
    m_scoundrel.init(&m_animationEngine);
    m_uiRenderer.setPlayerAndMatchData(m_freecell.playerData(), m_freecell.matchData());
    gameInputHandler = &m_freecell;
    gameHandler = &m_freecell;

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

            std::this_thread::sleep_until(targetFps);

            continue;
        }

        m_window.pollEvents();
        Timer::update();

        gameHandler->update();
        m_animationEngine.update();
        for (ParticleSystem& p : m_ps)
        {
            p.update();
        }

        if (EventHolder::eventList.size() > 0)
        {
            Event e = EventHolder::eventList.pop().value();
            switch (e.type)
            {
                case Event::Type::Keypress:
                    onKeyboardPress((KeyCode) e.value);
                    break;
                case Event::Type::GameWin:
                    onGameWin();
                    break;
                case Event::Type::RestartParticles:
                    for (ParticleSystem& ps : m_ps)
                    {
                        ps.start();
                    }
                    break;
                default:
            }
        }

        m_uiRenderer.render();
        m_vulkanRenderer.render(
            gameHandler->cards(),
            gameHandler->cardBgs(),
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

auto Solitaire::onKeyboardPress(KeyCode keyCode) -> void
{
    switch (keyCode)
    {
        case KeyCode::U:
        {
            Event e{ .type = Event::Type::Undo };
            EventHolder::eventList.push_back(e);
            break;
        }
        case KeyCode::R:
        {
            Event e{ .type = Event::Type::Redo };
            EventHolder::eventList.push_back(e);
            break;
        }
        case KeyCode::E:
        {
            Event e{ .type = Event::Type::Restart };
            EventHolder::eventList.push_back(e);
            break;
        }
        case KeyCode::N:
        {
            Event e{ .type = Event::Type::NewGame };
            EventHolder::eventList.push_back(e);
            break;
        }
        case KeyCode::P:
        {
            Event e{ .type = Event::Type::Pause };
            EventHolder::eventList.push_back(e);
            break;
        }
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
            if (dynamic_cast<Freecell*>(gameInputHandler) != nullptr)
            {
                gameInputHandler = &m_scoundrel;
                gameHandler = &m_scoundrel;
            }
            else
            {
                gameInputHandler = &m_freecell;
                gameHandler = &m_freecell;
            }
            gameInputHandler->handleNewGame();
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

