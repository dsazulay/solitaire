#pragma once

#include <span>
#include <array>
#include <glm/vec2.hpp>

#include "../history.h"
#include "../card.h"
#include "../animation/animation_engine.h"
#include "freecell_boardmanager.h"
#include "freecell_gamelogic.h"
#include "freecell_datamanager.h"

struct Move
{
    CardStack* srcStack;
    CardStack* dstStack;
    int cardQuantity;
    glm::vec2 srcPos;
    glm::vec2 dstPos;

    auto swap() noexcept -> Move
    {
        Move newMove{dstStack, srcStack, cardQuantity, dstPos, srcPos};
        return newMove;
    }
};

class EventQueue;

class Freecell
{
    using IsLegalMoveFunc = bool(FreecellGameLogic::*)(CardEntity* card, const CardStack& stack);
public:
    Freecell();
    auto  init(AnimationEngine* engine, EventQueue* eventQueue) -> void;
    auto  update() -> void;

    auto handleClick(double xPos, double yPos, bool isDragging,
            bool isDragStart) -> void;
    auto handleDoubleClick(double xpos, double ypos) -> void;
    auto handleUndo() -> void;
    auto handleRedo() -> void;
    auto handleRestart() -> void;
    auto handleNewGame() -> void;
    auto handlePause() -> void;
    auto handlePrintCards() -> void;

    auto cards() -> std::span<CardEntity*>;
    auto cardBgs() -> std::span<CardBg>;

    auto playerData() -> PlayerData*;
    auto matchData() -> MatchData*;

private:
    auto createOpenCellsAndFoundations() -> void;
    auto playWinAnimation() -> void;
    auto handleClick(CardStack& stack, glm::vec2 dstPos,
            IsLegalMoveFunc isLegalMove) -> void;
    auto moveBackAndDeselectCard() -> void;
    auto winMoves(CardStack& src, std::span<CardStack> dst,
            std::span<float> dstAreaPos, IsLegalMoveFunc isLegalMove) -> void;
    auto tryMoveFromTo(CardStack& src, std::span<CardStack> dst,
            std::span<float> dstAreaPos, IsLegalMoveFunc isLegalMove) -> bool;


    GameState m_currentState{};
    MatchData m_matchData{};
    std::array<CardBg, SPECIAL_AREAS_SIZE * 4> m_specialAreas;

    FreecellDataManager m_dataManager;
    FreecellBoardManager m_boardManager;
    FreecellGameLogic m_gameLogic{};
    History<Move> m_history;
    AnimationEngine* animationEngine{};
    EventQueue* m_eventQueue{};
};

