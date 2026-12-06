/**
 * @file constant_medium.h
 * @brief Participating medium of constant density inside a boundary shape, such as fog or smoke. A
 *        ray travels a random distance through it, based on the density, before scattering with the
 *        medium's phase function material.
 */

#pragma once

#include "rt/geometry/hittable.h"
#include "rt/materials/media/isotropic.h"
#include "rt/materials/textures/texture.h"

namespace rt
{
class ConstantMedium : public Hittable
{
public:
    ConstantMedium(shared_ptr<Hittable> boundary, float density, shared_ptr<Texture> albedo_texture)
        : boundary(boundary), negative_inverse_density(-1 / density),
          phase_function(make_shared<Isotropic>(albedo_texture))
    {
    }

    // Any material can be the phase function, for example anisotropic or GlowingMedium
    ConstantMedium(shared_ptr<Hittable> boundary, float density,
                   shared_ptr<Material> phase_function)
        : boundary(boundary), negative_inverse_density(-1 / density), phase_function(phase_function)
    {
    }

    ConstantMedium(shared_ptr<Hittable> boundary, float density, const color& albedo)
        : boundary(boundary), negative_inverse_density(-1 / density),
          phase_function(make_shared<Isotropic>(albedo))
    {
    }

    bool hit(const Ray& incoming, Interval t_range, HitRecord& record) const override
    {
        HitRecord entry_record, exit_record;

        if (!boundary->hit(incoming, Interval::universe, entry_record))
        {
            return false;
        }

        if (!boundary->hit(incoming, Interval(entry_record.t + 0.0001, INF), exit_record))
        {
            return false;
        }

        if (entry_record.t < t_range.min)
        {
            entry_record.t = t_range.min;
        }
        if (exit_record.t > t_range.max)
        {
            exit_record.t = t_range.max;
        }

        if (entry_record.t >= exit_record.t)
        {
            return false;
        }

        if (entry_record.t < 0)
        {
            entry_record.t = 0;
        }

        auto ray_length               = incoming.direction().length();
        auto distance_inside_boundary = (exit_record.t - entry_record.t) * ray_length;
        auto hit_distance             = negative_inverse_density * std::log(random_float());

        if (hit_distance > distance_inside_boundary)
        {
            return false;
        }

        record.t     = entry_record.t + hit_distance / ray_length;
        record.point = incoming.at(record.t);

        record.normal           = vec3f(1, 0, 0); // arbitrary
        record.front_face       = true;           // also arbitrary
        record.surface_material = phase_function.get();

        return true;
    }

    AABB bounding_box() const override { return boundary->bounding_box(); }

private:
    shared_ptr<Hittable> boundary;
    float negative_inverse_density;
    shared_ptr<Material> phase_function;
};
} // namespace rt
