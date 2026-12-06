/**
 * @file light_list.h
 * @brief The lights that shadow rays aim at, each picked in proportion to its weight. Stores each
 *        light once, so a heavy weight costs no extra intersection tests, and keeps pdf_value
 *        consistent with how random() picks.
 */

#pragma once

#include <vector>

#include "rt/geometry/hittable.h"
#include "rt/math/random.h"

namespace rt
{

/*
 * The lights the shadow rays aim at, each picked in proportion to its weight. Each light is
 * stored once, so a light of weight 3 costs one test in hit() and pdf_value(), not three as when
 * it was listed three times.
 */
class light_list : public hittable
{
public:
    // A weight of 0 or less leaves the light out: the shadow rays never aim at it
    void add(shared_ptr<hittable> light, float weight = 1.0f)
    {
        if (weight <= 0.0f)
        {
            return;
        }
        total_weight += weight;
        entries.push_back({light, light.get(), weight, total_weight});
        bounds = AABB(bounds, light->bounding_box());
    }

    bool empty() const { return entries.empty(); }

    // The closest light along the ray
    bool hit(const ray& incoming, interval t_range, hit_record& record) const override
    {
        bool hit_anything = false;
        for (const Entry& entry : entries)
        {
            if (entry.object->hit(incoming, t_range, record))
            {
                hit_anything = true;
                t_range.max  = record.t;
            }
        }
        return hit_anything;
    }

    // The weighted average of the lights' densities, matching how random() picks them
    float pdf_value(const point3f& origin, const vec3f& direction) const override
    {
        float sum = 0.0f;
        for (const Entry& entry : entries)
        {
            sum += entry.weight * entry.object->pdf_value(origin, direction);
        }
        return entries.empty() ? 0.0f : sum / total_weight;
    }

    vec3f random(const point3f& origin) const override
    {
        if (entries.empty())
        {
            return vec3f(1, 0, 0);
        }
        // The first light whose running total passes a uniform pick in [0, total_weight)
        const float pick = random_float() * total_weight;
        size_t low = 0, high = entries.size() - 1;
        while (low < high)
        {
            size_t middle = (low + high) / 2;
            if (entries[middle].running_total > pick)
            {
                high = middle;
            }
            else
            {
                low = middle + 1;
            }
        }
        return entries[low].object->random(origin);
    }

    AABB bounding_box() const override { return bounds; }

private:
    struct Entry
    {
        shared_ptr<hittable> owned;
        const hittable* object; // raw pointer for the hot path
        float weight;
        float running_total; // sum of the weights up to and including this one
    };

    std::vector<Entry> entries;
    float total_weight = 0.0f;
    AABB bounds;
};

} // namespace rt
