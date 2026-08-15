#include "scoundrel.h"
#include "../event.h"
#include "scoundrel_boardmanager.h"

constexpr const int MAX_LIFE = 20;

auto Scoundrel::init(AnimationEngine* engine) -> void
{
    animationEngine = engine;
    m_boardManager.createBgCards();
    m_boardManager.createDeck();
    m_boardManager.shuffleDeck();
    m_boardManager.fillTable();
    m_boardManager.fillRoom();
    m_boardManager.updateCardList();
    m_life = MAX_LIFE;
    m_currentState = GameState::Playing;
    m_runnedLastRoom = false;
}

auto Scoundrel::update() -> void
{
    if (EventHolder::eventList.size() > 0)
    {
        Event& e = EventHolder::eventList[0];
        switch (e.type)
        {
            case Event::Type::DragStart:
                handleClick(e.floatValue, e.floatValue2, true, true);
                break;
            case Event::Type::DragEnd:
                handleClick(e.floatValue, e.floatValue2, true, false);
                break;
            case Event::Type::DoubleClick:
                handleDoubleClick(e.floatValue, e.floatValue2);
                break;
            case Event::Type::NewGame:
                handleNewGame();
                break;
            case Event::Type::Restart:
                handleRestart();
                break;
            case Event::Type::Undo:
                handleUndo();
                break;
            case Event::Type::Redo:
                handleRedo();
                break;
            default:
        }
    }
}

auto Scoundrel::moveBackAndDeselectCard() -> void
{
    auto card = m_boardManager.getCardSelected().value();
    std::span<CardEntity*> cards(&card.stack->back(), 1);
    MovingAnimation m(cards, card.stack->back()->transform.pos(),
            card.selectionPos);
    animationEngine->addMovingAnimation(m);

    m_boardManager.deselectCard();
    animationEngine->stopDraggingAnimation();
}

auto Scoundrel::handleClick(double xpos, double ypos, bool isDragging,
            bool isDragStart) -> void
{
    if (m_currentState != GameState::Playing)
        return;

    if (animationEngine->getMovingAnimationQuantity() > 0)
    {
        LOG_WARN("Can't input while card is moving!");
        return;
    }

    auto areaClicked = m_boardManager.getStackAndPos(xpos, ypos);
    if (!areaClicked.has_value())
    {
        if (!m_boardManager.getCardSelected().has_value())
            return;
        moveBackAndDeselectCard();
        return;
    }

    auto cardClicked = areaClicked.value();
    if (!m_boardManager.getCardSelected().has_value())
    {
        if (!isDragStart)
            return;

        int stackSize = static_cast<int>(cardClicked.stack->size());
        if (stackSize == 0)
        {
            LOG_INFO("Cannot select empty stack");
            return;
        }

        if (cardClicked.area == ScoundrelArea::Dungeon)
        {
            if (m_boardManager.getNumberOfAvailableCards() > 1)
            {
                LOG_INFO("You need to have cleared at least 3 cards");
                return;
            }
            m_boardManager.clearTableForNextFloor();
            m_boardManager.fillRoom();
            m_boardManager.updateCardList();
            m_runnedLastRoom = false;
            return;
        }

        if (cardClicked.area != ScoundrelArea::Room)
        {
            LOG_INFO("Cannot select this");
            return;
        }

        std::span<CardEntity*> cards(&cardClicked.stack->back(), 1);
        animationEngine->addDraggingAnimation(DraggingAnimation{ cards });

        m_boardManager.selectCard(cardClicked);
        return;
    }

    auto cardSelected = m_boardManager.getCardSelected().value();
    if (cardClicked.area == ScoundrelArea::Room)
    {
        LOG_INFO("Nothing to do");
        moveBackAndDeselectCard();
        return;
    }
    if (cardClicked.area == ScoundrelArea::Potion)
    {
        if (cardSelected.stack->back()->card.suit != 0)
        {
            LOG_INFO("Can only move hearts cards to potion slot");
            moveBackAndDeselectCard();
            return;
        }
        if (cardClicked.stack->size() > 0)
        {
            LOG_INFO("Your life won't change");
            m_life -= cardSelected.stack->back()->card.number + 1;
        }
        m_life = glm::min(MAX_LIFE,
                          m_life + cardSelected.stack->back()->card.number + 1);
        executeMove(cardSelected, cardClicked);
        LOG_INFO("{}", m_life);
        return;
    }
    if (cardClicked.area == ScoundrelArea::Hands)
    {
        if (cardSelected.stack->back()->card.suit % 2 == 0)
        {
            LOG_INFO("can only fight mosters");
            moveBackAndDeselectCard();
            return;
        }
        m_life -= cardSelected.stack->back()->card.number + 1;
        executeMove(cardSelected, cardClicked);
        LOG_INFO("{}", m_life);
        if (m_life <= 0)
        {
            m_currentState = GameState::Won;
            LOG_INFO("You died!");
        }
        return;
    }
    if (cardClicked.area == ScoundrelArea::Weapon)
    {
        int suit = cardSelected.stack->back()->card.suit;
        if (suit == 0)
        {
            LOG_INFO("can't use here");
            moveBackAndDeselectCard();
            return;
        }
        if (suit == 2)
        {
            if (cardClicked.stack->size() != 0)
            {
                LOG_INFO("Cannot have more than one weapon");
                moveBackAndDeselectCard();
                return;
            }
            executeMove(cardSelected, cardClicked);
            return;
        }
        if (cardClicked.stack->size() == 0)
        {
            LOG_INFO("you need a weapon");
            moveBackAndDeselectCard();
            return;
        }

        auto& weaponStack = m_boardManager.board().weapon;
        int lastMonsterPower = weaponStack.back()->card.number;
        int monsterPower = cardSelected.stack->back()->card.number;
        if (weaponStack.size() > 1 && monsterPower > lastMonsterPower)
        {
            LOG_INFO("can't fight stronger mosters than the last one");
            moveBackAndDeselectCard();
            return;
        }

        int weaponValue = weaponStack[0]->card.number;
        m_life += glm::min(0, weaponValue - monsterPower);
        executeMove(cardSelected, cardClicked);
        LOG_INFO("{}", m_life);
        if (m_life <= 0)
        {
            m_currentState = GameState::Won;
            LOG_INFO("You died!");
        }
    }
}

auto Scoundrel::handleDoubleClick(double xpos, double ypos) -> void
{
    if (animationEngine->getMovingAnimationQuantity() > 0)
    {
        LOG_WARN("Can't input while card is moving!");
        return;
    }

    auto areaClicked = m_boardManager.getStackAndPos(xpos, ypos);
    if (!areaClicked.has_value())
        return;

    if (areaClicked->area == ScoundrelArea::Dungeon)
    {
        if (m_boardManager.getNumberOfAvailableCards() == 4 && !m_runnedLastRoom)
        {
            m_boardManager.run();
            m_boardManager.fillRoom();
            m_boardManager.updateCardList();
            m_runnedLastRoom = true;
            return;
        }
        LOG_INFO("Can only run when all 4 rooms are available");
        return;
    }

    if (areaClicked->area == ScoundrelArea::Weapon)
    {
        m_boardManager.discardWeapon();
        m_boardManager.updateCardList();
    }
}

auto Scoundrel::handleNewGame() -> void
{
    m_boardManager.resetBgCards();
    m_boardManager.emptyTable();
    m_boardManager.shuffleDeck();
    m_boardManager.fillTable();
    m_boardManager.fillRoom();
    m_boardManager.updateCardList();
    m_life = MAX_LIFE;
    m_currentState = GameState::Playing;
    m_runnedLastRoom = false;
}

auto Scoundrel::cards() -> std::span<CardEntity*>
{
    return m_boardManager.board().cards;
}

auto Scoundrel::cardBgs() -> std::span<CardBg>
{
    return m_boardManager.board().cardBgs;
}

auto Scoundrel::executeMove(CardClickedScoundrel& selected,
                           CardClickedScoundrel& dst) -> void
{
    CardStack* srcStack = selected.stack;
    CardStack* dstStack = dst.stack;
    glm::vec2 srcPos = srcStack->back()->transform.pos();
    glm::vec2 dstPos = dst.pos;
    std::span<CardEntity*> cards(&srcStack->back(), 1);
    MovingAnimation m(cards, srcPos, dstPos, [&, srcStack, dstStack]()
    {
        m_boardManager.moveCard(*srcStack, *dstStack, 1);
    });
    animationEngine->addMovingAnimation(m);

    m_boardManager.deselectCard();
    animationEngine->stopDraggingAnimation();
}

