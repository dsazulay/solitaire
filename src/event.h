#pragma once

#include "base/types.h"
#include "base/circular_array.h"
#include "keycodes.h"

#include <optional>
#include <variant>

struct KeyPressEvent         { KeyCode key; };
struct DragStartEvent        { f32 x; f32 y; };
struct DragEndEvent          { f32 x; f32 y; };
struct DoubleClickEvent      { f32 x; f32 y; };

struct NewGameEvent          {};
struct RestartEvent          {};
struct PauseEvent            {};
struct UndoEvent             {};
struct RedoEvent             {};
struct GameWinEvent          {};

struct RecompileShadersEvent {};
struct PrintCardsEvent       {};
struct RestartParticlesEvent {};

using Event = std::variant<
    KeyPressEvent,
    DragStartEvent,
    DragEndEvent,
    DoubleClickEvent,
    NewGameEvent,
    RestartEvent,
    PauseEvent,
    UndoEvent,
    RedoEvent,
    GameWinEvent,
    RecompileShadersEvent,
    PrintCardsEvent,
    RestartParticlesEvent
>;

class EventQueue
{
public:
    static constexpr u32 Capacity = 64;

    auto push(const Event& event) -> void;
    auto pop() -> std::optional<Event>;
    auto clear() -> void;
    [[nodiscard]] auto empty() const -> bool;
    [[nodiscard]] auto full() const -> bool;
    [[nodiscard]] auto size() const -> u32;

private:
    CircularArray<Event, Capacity> m_queue;
};

