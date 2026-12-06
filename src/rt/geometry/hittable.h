/**
 * @file hittable.h
 * @brief Base interface for everything a ray can hit: closest hit, any-hit occlusion for shadow
 *        rays, bounding box, and light sampling (pdf_value and random). Also defines the hit
 *        record, and the Translate and RotateY wrappers that move another hittable.
 */

#pragma once

#include "rt/math/ray.h"
#include "rt/math/random.h"
#include "rt/math/functions.h"
#include "rt/math/vector.h"
#include "rt/geometry/AABB.h"

namespace rt
{
class Material;

class HitRecord
{
public:
    point3f point;
    vec3f normal;
    float t;
    float u, v;
    bool front_face;
    const Material* surface_material = nullptr; // Non-owning: objects keep their material alive

    // Orients the normal against the ray (and sets front_face); outward_normal must be unit length
    void set_face_normal(const Ray& incoming, const vec3f& outward_normal)
    {
        front_face = (dot(incoming.direction(), outward_normal) < 0);
        normal     = front_face ? outward_normal : -outward_normal;
    }
};

class Hittable
{
protected:
    Hittable() {}

public:
    virtual ~Hittable() = default;

    virtual bool hit(const Ray& incoming, Interval t_range, HitRecord& record) const = 0;

    /*
     * Whether anything blocks the ray within t_range, for shadow rays. Unlike hit() it may stop
     * at the first hit it finds rather than the closest, and it reports no details. Overridden
     * where that saves work (BvhNode, HittableList and the transforms that wrap them).
     */
    virtual bool occluded(const Ray& incoming, Interval t_range) const
    {
        HitRecord record;
        return hit(incoming, t_range, record);
    }

    virtual AABB bounding_box() const = 0;

    /// Density (over solid angle) of picking `direction` from `origin` via random().
    /// Only needed for objects used as lights in importance sampling.
    virtual float pdf_value(const point3f& origin, const vec3f& direction) const { return 0.0f; }

    /// Random direction from `origin` toward this object.
    virtual vec3f random(const point3f& origin) const { return vec3f(1, 0, 0); }
};

class Translate : public Hittable
{
public:
    Translate(shared_ptr<Hittable> object, const vec3f& offset) : object(object), offset(offset)
    {
        bounds = object->bounding_box() + offset;
    }

    bool hit(const Ray& incoming, Interval t_range, HitRecord& record) const override
    {
        // Move the ray backwards by the offset
        Ray offset_ray(incoming.origin() - offset, incoming.direction(), incoming.time());

        if (!object->hit(offset_ray, t_range, record))
        {
            return false;
        }

        // Move the intersection point forwards by the offset
        record.point += offset;

        return true;
    }

    bool occluded(const Ray& incoming, Interval t_range) const override
    {
        return object->occluded(
            Ray(incoming.origin() - offset, incoming.direction(), incoming.time()), t_range);
    }

    AABB bounding_box() const override { return bounds; }

private:
    shared_ptr<Hittable> object;
    vec3f offset;
    AABB bounds;
};

class RotateY : public Hittable
{
public:
    RotateY(shared_ptr<Hittable> object, float angle_degrees) : object(object)
    {
        float radians = degrees_to_radians(angle_degrees);
        sin_theta     = std::sin(radians);
        cos_theta     = std::cos(radians);
        bounds        = object->bounding_box();

        point3f min(INF, INF, INF);
        point3f max(-INF, -INF, -INF);

        for (int i = 0; i < 2; i++)
        {
            for (int j = 0; j < 2; j++)
            {
                for (int k = 0; k < 2; k++)
                {
                    auto x = i * bounds.x.max + (1 - i) * bounds.x.min;
                    auto y = j * bounds.y.max + (1 - j) * bounds.y.min;
                    auto z = k * bounds.z.max + (1 - k) * bounds.z.min;

                    auto rotated_x = cos_theta * x + sin_theta * z;
                    auto rotated_z = -sin_theta * x + cos_theta * z;

                    vec3f tester(rotated_x, y, rotated_z);

                    for (int axis = 0; axis < 3; axis++)
                    {
                        min[axis] = std::fmin(min[axis], tester[axis]);
                        max[axis] = std::fmax(max[axis], tester[axis]);
                    }
                }
            }
        }
        bounds = AABB(min, max);
    }

    // avoid annoying type cast warning
    template <typename T>
    RotateY(std::shared_ptr<Hittable> object, T angle_degrees)
        : RotateY(object, static_cast<float>(angle_degrees))
    {
    }

    bool hit(const Ray& incoming, Interval t_range, HitRecord& record) const override
    {
        if (!object->hit(to_object_space(incoming), t_range, record))
        {
            return false;
        }

        // Transform the intersection from object space back to world space.
        record.point = point3f((cos_theta * record.point.x()) + (sin_theta * record.point.z()),
                               record.point.y(),
                               (-sin_theta * record.point.x()) + (cos_theta * record.point.z()));

        record.normal = vec3f((cos_theta * record.normal.x()) + (sin_theta * record.normal.z()),
                              record.normal.y(),
                              (-sin_theta * record.normal.x()) + (cos_theta * record.normal.z()));

        return true;
    }

    bool occluded(const Ray& incoming, Interval t_range) const override
    {
        return object->occluded(to_object_space(incoming), t_range);
    }

    AABB bounding_box() const override { return bounds; }

private:
    // Transform the ray from world space to object space
    Ray to_object_space(const Ray& incoming) const
    {
        auto origin =
            point3f((cos_theta * incoming.origin().x()) - (sin_theta * incoming.origin().z()),
                    incoming.origin().y(),
                    (sin_theta * incoming.origin().x()) + (cos_theta * incoming.origin().z()));

        auto direction =
            vec3f((cos_theta * incoming.direction().x()) - (sin_theta * incoming.direction().z()),
                  incoming.direction().y(),
                  (sin_theta * incoming.direction().x()) + (cos_theta * incoming.direction().z()));

        return Ray(origin, direction, incoming.time());
    }

    shared_ptr<Hittable> object;
    float sin_theta;
    float cos_theta;
    AABB bounds;
};

} // namespace rt
