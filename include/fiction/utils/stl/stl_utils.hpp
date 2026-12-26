/*
 * Copyright (c) 2018 - 2023 Marcel Walter
 * Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

/**
 * @file
 * @brief A searchable priority queue and a relaxed `std::find_first_of`.
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include <algorithm>
#include <ctime>
#include <functional>
#include <iterator>
#include <queue>
#include <vector>

namespace fiction::utils::stl
{

/**
 * A derivative of `std::find_first_of` that uses the example implementation given at
 * https://en.cppreference.com/w/cpp/algorithm/find_first_of.
 *
 * This version searches the range `[first, last)` for any two consecutive elements of the elements in the range
 * `[s_first, s_last)`, i.e., for a 2-element sub-sequence shared between the ranges.
 *
 * Example: Let two ranges be `[0, 1, 1, 2, 3, 3]` and `[1, 2, 3, 3]`. A call to `find_first_two_of` would return an
 * iterator to index 2, i.e., the second `1` in the first list, because the 2-element sub-sequence `[1,2]` is shared
 * between the two ranges.
 *
 * Exceptions from iterator operations and element comparisons propagate to the caller.
 *
 * @tparam InputIt must meet the requirements of `LegacyRandomAccessIterator` (the implementation subtracts from and
 * adds to `last`/`s_last`, which forward iterators do not support).
 * @tparam ForwardIt must meet the requirements of `LegacyRandomAccessIterator` (see above).
 * @param first Begin of the range to examine.
 * @param last End of the range to examine.
 * @param s_first Begin of the range to search for.
 * @param s_last End of the range to search for.
 * @return Iterator in the range `[first, last)` to the first position of the first 2-element sub-sequence shared
 * between the two ranges, or `last` if either range has fewer than two elements or no shared sub-sequence exists.
 */
template <std::random_access_iterator InputIt, std::random_access_iterator ForwardIt>
InputIt find_first_two_of(InputIt first, InputIt last, ForwardIt s_first, ForwardIt s_last)
{
    if (last - first < 2 || s_last - s_first < 2)
    {
        return last;
    }

    for (; first != last - 1; ++first)
    {
        for (ForwardIt it = s_first; it != s_last - 1; ++it)
        {
            if (*first == *it && *(first + 1) == *(it + 1))
            {
                return first;
            }
        }
    }

    return last;
}
/**
 * An extension of `std::priority_queue` that allows searching the underlying container. The implementation is based on
 * https://stackoverflow.com/questions/16749723/how-i-can-find-value-in-priority-queue.
 *
 * Both `find` overloads and `contains` propagate exceptions from iterator operations and element comparisons.
 *
 * @tparam T The type of the stored elements.
 * @tparam Container The type of the underlying container.
 * @tparam Compare A Compare type providing a strict weak ordering.
 */
template <class T, class Container = std::vector<T>, class Compare = std::less<typename Container::value_type>>
class searchable_priority_queue : public std::priority_queue<T, Container, Compare>
{
  public:
    /** @brief Mutable iterator over the underlying container. */
    using iterator = typename std::priority_queue<T, Container, Compare>::container_type::iterator;
    /** @brief Constant iterator over the underlying container. */
    using const_iterator = typename std::priority_queue<T, Container, Compare>::container_type::const_iterator;

    /** @brief Returns an iterator to the first stored element. */
    iterator begin() noexcept
    {
        return this->c.begin();
    }
    /** @brief Returns an iterator to the first stored element. */
    const_iterator begin() const noexcept
    {
        return this->c.begin();
    }
    /** @brief Returns an iterator past the last stored element. */
    iterator end() noexcept
    {
        return this->c.end();
    }
    /** @brief Returns an iterator past the last stored element. */
    const_iterator end() const noexcept
    {
        return this->c.end();
    }
    /** @brief Returns a constant iterator to the first stored element. */
    const_iterator cbegin() const noexcept
    {
        return this->c.cbegin();
    }
    /** @brief Returns a constant iterator past the last stored element. */
    const_iterator cend() const noexcept
    {
        return this->c.cend();
    }
    /**
     * Returns an iterator to the provided value if it is contained in the priority queue. Returns an iterator to
     * the end of the stored container otherwise.
     *
     * @param val Value to search for.
     * @return Iterator to the stored value or to the end of the container if `val` is not contained.
     */
    iterator find(const T& val)
    {
        return std::ranges::find(*this, val);
    }
    /**
     * Returns a `const_iterator` to the provided value if it is contained in the priority queue. Returns an iterator to
     * the end of the stored container otherwise.
     *
     * @param val Value to search for.
     * @return Iterator to the stored value or to the end of the container if `val` is not contained.
     */
    const_iterator find(const T& val) const
    {
        return std::ranges::find(*this, val);
    }
    /**
     * Returns `true` if the provided value is stored in the queue and `false` otherwise.
     *
     * @param val Value to search for.
     * @return `true` iff `val` is contained in the priority queue.
     */
    bool contains(const T& val) const
    {
        return find(val) != this->c.cend();
    }
};
/**
 * Thread-safe version of `std::localtime`.
 *
 * @param time The time to convert.
 * @return The `std::tm` representation of the given time.
 */
[[nodiscard]] inline std::tm safe_localtime(const std::time_t time) noexcept
{
    std::tm tm_snapshot{};
#ifdef _WIN32
    localtime_s(&tm_snapshot, &time);
#else
    localtime_r(&time, &tm_snapshot);
#endif
    return tm_snapshot;
}

}  // namespace fiction::utils::stl
