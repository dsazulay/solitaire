#pragma once

#include "scoundrel_boardmanager.h"
#include "../animation/animation_engine.h"

class Scoundrel
{
public:
    auto init(AnimationEngine* engine) -> void;
    auto update() -> void;

    auto handleClick(double xpos, double ypos, bool isDragging,
            bool isDragStart) -> void;
    auto handleDoubleClick(double xpos, double ypos) -> void;
    auto handleNewGame() -> void;

    auto cards() -> std::span<CardEntity*>;
    auto cardBgs() -> std::span<CardBg>;

private:
    auto executeMove(CardClickedScoundrel& selected,
                     CardClickedScoundrel& dst) -> void;
    auto moveBackAndDeselectCard() -> void;

    GameState m_currentState;
    int m_life;
    bool m_runnedLastRoom;
    ScoundrelBoardManager m_boardManager;
    AnimationEngine* animationEngine;
};
