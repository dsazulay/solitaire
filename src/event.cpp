#include "event.h"

#include "base/logger.h"

auto EventQueue::push(const Event& event) -> void
{
    if (m_queue.full())
    {
        logger::logWarning("Event queue is full (capacity {}), overwriting oldest event", Capacity);
    }

    m_queue.push_back(event);
}

auto EventQueue::pop() -> std::optional<Event>
{
    return m_queue.pop();
}

auto EventQueue::clear() -> void
{
    m_queue.clear();
}

auto EventQueue::empty() const -> bool
{
    return m_queue.empty();
}

auto EventQueue::full() const -> bool
{
    return m_queue.full();
}

auto EventQueue::size() const -> u32
{
    return m_queue.size();
}
