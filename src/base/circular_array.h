#pragma once

#include "types.h"
#include <array>
#include <optional>
#include <type_traits>
#include <utility>

template<typename T, u32 N>
class CircularArray 
{
    static_assert(N > 0, "CircularArray capacity must be greater than 0");

public:
    template<bool IsConst>
    class IteratorImpl
    {
    public:
        using iterator_category = std::random_access_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = std::conditional_t<IsConst, const T*, T*>;
        using reference         = std::conditional_t<IsConst, const T&, T&>;

        IteratorImpl() = default;
        IteratorImpl(std::conditional_t<IsConst, const CircularArray*, CircularArray*> container, u32 index)
            : m_container(container), m_index(index) {}

        template<bool OtherConst, typename = std::enable_if_t<IsConst && !OtherConst>>
        IteratorImpl(const IteratorImpl<OtherConst>& other)
            : m_container(other.m_container), m_index(other.m_index) {}

        auto operator*() const -> reference { return (*m_container)[m_index]; }
        auto operator->() const -> pointer  { return &(*m_container)[m_index]; }

        auto operator++() -> IteratorImpl& { ++m_index; return *this; }
        auto operator++(int) -> IteratorImpl { IteratorImpl tmp = *this; ++m_index; return tmp; }

        auto operator--() -> IteratorImpl& { --m_index; return *this; }
        auto operator--(int) -> IteratorImpl { IteratorImpl tmp = *this; --m_index; return tmp; }

        auto operator+=(difference_type n) -> IteratorImpl&
        {
            m_index = static_cast<u32>(static_cast<difference_type>(m_index) + n);
            return *this;
        }
        auto operator-=(difference_type n) -> IteratorImpl&
        {
            m_index = static_cast<u32>(static_cast<difference_type>(m_index) - n);
            return *this;
        }

        friend auto operator+(IteratorImpl it, difference_type n) -> IteratorImpl { it += n; return it; }
        friend auto operator+(difference_type n, IteratorImpl it) -> IteratorImpl { it += n; return it; }
        friend auto operator-(IteratorImpl it, difference_type n) -> IteratorImpl { it -= n; return it; }
        friend auto operator-(const IteratorImpl& lhs, const IteratorImpl& rhs) -> difference_type
        {
            return static_cast<difference_type>(lhs.m_index) - static_cast<difference_type>(rhs.m_index);
        }

        auto operator[](difference_type n) const -> reference { return *(*this + n); }
        auto operator<=>(const IteratorImpl& other) const = default;
    private:
        template<bool> friend class IteratorImpl;
        std::conditional_t<IsConst, const CircularArray*, CircularArray*> m_container{ nullptr };
        u32 m_index{ 0 };
    };

    using iterator       = IteratorImpl<false>;
    using const_iterator = IteratorImpl<true>;

    auto push_back(const T& t) -> void
    {
        array[tail] = t;
        advanceAfterPush();
    }

    auto push_back(T&& t) -> void
    {
        array[tail] = std::move(t);
        advanceAfterPush();
    }

    auto pop() -> std::optional<T>
    {
        if (count == 0)
        {
            return std::nullopt;
        }

        u32 current = head;
        T value = std::move(array[current]);
        head = wrapIndex(head + 1);
        --count;
        return value;
    }

    auto clear() -> void
    {
        head = 0;
        tail = 0;
        count = 0;
    }

    auto remove_at(u32 index) -> std::optional<T>
    {
        if (index >= count)
        {
            return std::nullopt;
        }

        u32 target = wrapIndex(head + index);
        T removed = std::move(array[target]);

        if (index < (count / 2))
        {
            for (u32 i = index; i > 0; --i)
            {
                u32 current = wrapIndex(head + i);
                u32 prev = wrapIndex(head + i - 1);
                array[current] = std::move(array[prev]);
            }
            array[head] = T{};
            head = wrapIndex(head + 1);
        }
        else
        {
            for (u32 i = index; i + 1 < count; ++i)
            {
                u32 current = wrapIndex(head + i);
                u32 next = wrapIndex(head + i + 1);
                array[current] = std::move(array[next]);
            }
            tail = wrapIndex(tail + N - 1);
            array[tail] = T{};
        }

        --count;
        return removed;
    }

    auto swap_remove_at(u32 index) -> std::optional<T>
    {
        if (index >= count)
        {
            return std::nullopt;
        }

        u32 target = wrapIndex(head + index);
        u32 last = wrapIndex(head + count - 1);
        T removed = std::move(array[target]);

        if (target != last)
        {
            array[target] = std::move(array[last]);
        }

        tail = wrapIndex(tail + N - 1);
        array[tail] = T{};
        --count;
        return removed;
    }

    [[nodiscard]] auto front() -> T&
    {
        return array[head];
    }
    [[nodiscard]] auto front() const -> const T&
    {
        return array[head];
    }
    [[nodiscard]] auto operator[](u32 index) -> T&
    {
        return array[wrapIndex(head + index)];
    }
    [[nodiscard]] auto operator[](u32 index) const -> const T&
    {
        return array[wrapIndex(head + index)];
    }
    [[nodiscard]] auto size() const -> u32
    {
        return count;
    }
    [[nodiscard]] auto empty() const -> bool
    {
        return count == 0;
    }
    [[nodiscard]] auto full() const -> bool
    {
        return count == N;
    }

    [[nodiscard]] auto begin() -> iterator { return iterator(this, 0); }
    [[nodiscard]] auto end()   -> iterator { return iterator(this, count); }

    [[nodiscard]] auto begin() const -> const_iterator { return const_iterator(this, 0); }
    [[nodiscard]] auto end()   const -> const_iterator { return const_iterator(this, count); }

    [[nodiscard]] auto cbegin() const -> const_iterator { return const_iterator(this, 0); }
    [[nodiscard]] auto cend()   const -> const_iterator { return const_iterator(this, count); }

private:
    static constexpr auto wrapIndex(u32 index) -> u32
    {
        if constexpr ((N & (N - 1)) == 0)
        {
            return index & (N - 1);
        }
        else
        {
            return index % N;
        }
    }

    auto advanceAfterPush() -> void
    {
        tail = wrapIndex(tail + 1);
        if (count == N)
        {
            head = wrapIndex(head + 1);
        }
        else
        {
            ++count;
        }
    }

    std::array<T, N> array{};
    u32 head{ 0 };
    u32 tail{ 0 };
    u32 count{ 0 };
};
