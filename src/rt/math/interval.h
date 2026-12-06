/**
 * @file interval.h
 * @brief Real interval [min, max] with containment, clamping, expansion and the empty and universe
 *        intervals. Used for ray t ranges and as the axes of bounding boxes.
 */

#pragma once
#include <cassert>

#include "rt/math/constants.h"

namespace rt
{

// an interval class to manage real-valued intervals with a minimum and a maximum
class Interval
{
public:
    float min, max;

    Interval() : min(+INF), max(-INF) {}

    Interval(float min, float max) : min(min), max(max) {}

    Interval(const Interval& first, const Interval& second)
    {
        // Create the interval tightly enclosing the two input intervals.
        min = first.min <= second.min ? first.min : second.min;
        max = first.max >= second.max ? first.max : second.max;
    }

    float size() const { return max - min; }

    bool contains(float value) const { return min <= value && value <= max; }

    bool surrounds(float value) const { return min < value && value < max; }

    float clamp(float value) const
    {
        if (value < min)
        {
            return min;
        }
        if (value > max)
        {
            return max;
        }
        return value;
    }

    Interval expand(float delta) const
    {
        auto padding = delta / 2;
        return Interval(min - padding, max + padding);
    }

    static const Interval empty, universe;
};

inline const Interval Interval::empty    = Interval(+INF, -INF);
inline const Interval Interval::universe = Interval(-INF, +INF);

inline Interval operator+(const Interval& range, float displacement)
{
    return Interval(range.min + displacement, range.max + displacement);
}

inline Interval operator+(float displacement, const Interval& range)
{
    return range + displacement;
}

} // namespace rt
