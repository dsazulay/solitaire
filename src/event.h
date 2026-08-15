#pragma once

#include "base/types.h"
#include "base/circular_array.h"

struct Event
{
    enum class Type : i32
    {
        None = 0,
        Keypress,
        DragStart,
        DragEnd,
        DoubleClick,

        NewGame,
        Restart,
        Pause,
        GameWin,
        Undo,
        Redo,

        RecompileShaders,
        PrintCards,
        RestartParticles,
    };

    Type type{};
    i32 value{};
    f32 floatValue{};
    f32 floatValue2{};
};

class EventHolder
{
public:
    static CircularArray<Event, 32> eventList;
};

