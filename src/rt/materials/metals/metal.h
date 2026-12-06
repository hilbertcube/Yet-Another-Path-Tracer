/**
 * @file metal.h
 * @brief Simple metal from Ray Tracing in One Weekend: a mirror reflection with an optional random
 *        fuzz, absorbing rays fuzzed below the surface.
 */

#pragma once

#include "rt/materials/material.h"

namespace rt
{

class Metal : public Material
{
private:
    color albedo;
    float fuzz;

public:
    Metal(const color& albedo, float fuzz) : albedo(albedo), fuzz(fuzz < 1 ? fuzz : 1) {}

    bool scatter(const Ray& incoming, const HitRecord& record,
                 ScatterRecord& scattering) const override
    {
        vec3f reflected = reflect(incoming.direction(), record.normal);
        reflected       = unit_vector(reflected) + (fuzz * random_unit_vector<float, 3>());

        scattering.attenuation   = albedo;
        scattering.direction_pdf = nullptr;
        scattering.is_specular   = true;
        scattering.specular_ray  = Ray(record.point, reflected, incoming.time());

        // Absorb fuzzed reflections that end up below the surface
        return dot(reflected, record.normal) > 0;
    }

    bool needs_uv() const override { return false; }
};

} // namespace rt
