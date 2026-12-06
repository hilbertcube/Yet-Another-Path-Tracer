/**
 * @file hittable_list.h
 * @brief A list of hittables treated as one object: it finds the closest hit among them, answers
 *        shadow-ray occlusion and keeps their combined bounding box. As a light it samples one
 *        member at random and averages their densities.
 */

#pragma once

#include <memory>
#include <vector>

#include "rt/geometry/hittable.h"
#include "rt/math/random.h"

namespace rt
{

// a list of hittable objects
class HittableList : public Hittable
{
public:
    // an array of pointers to hittable objects
    std::vector<shared_ptr<Hittable>> objects;

    HittableList() {}

    HittableList(shared_ptr<Hittable> object) { add(object); }

    void clear() { objects.clear(); }

    void add(shared_ptr<Hittable> object)
    {
        objects.push_back(object);
        bounds = AABB(bounds, object->bounding_box());
    }

    bool hit(const Ray& incoming, Interval t_range, HitRecord& record) const override
    {
        HitRecord candidate;
        bool hit_anything  = false;
        auto closes_so_far = t_range.max;

        for (const auto& object : objects)
        {
            if (object->hit(incoming, Interval(t_range.min, closes_so_far), candidate))
            {
                hit_anything  = true;
                closes_so_far = candidate.t;
                record        = candidate;
            }
        }

        return hit_anything;
    }

    bool occluded(const Ray& incoming, Interval t_range) const override
    {
        for (const auto& object : objects)
        {
            if (object->occluded(incoming, t_range))
            {
                return true;
            }
        }
        return false;
    }

    float pdf_value(const point3f& origin, const vec3f& direction) const override
    {
        if (objects.empty())
        {
            return 0.0f;
        }

        float weight = 1.0f / objects.size();
        float sum    = 0.0f;
        for (const auto& object : objects)
        {
            sum += weight * object->pdf_value(origin, direction);
        }
        return sum;
    }

    vec3f random(const point3f& origin) const override
    {
        if (objects.empty())
        {
            return vec3f(1, 0, 0);
        }
        int last = static_cast<int>(objects.size()) - 1;
        return objects[random_int(0, last)]->random(origin);
    }

    AABB bounding_box() const override { return bounds; }

private:
    AABB bounds;
};

} // namespace rt
