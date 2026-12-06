/**
 * @file diffuse_light.h
 * @brief Emissive material for area lights: one-sided, emitting a texture's color from the front
 *        face only, and scattering no light.
 */

#pragma once

#include "rt/materials/material.h"

namespace rt
{

class DiffuseLight : public Material
{
public:
    DiffuseLight(shared_ptr<Texture> emission_texture) : emission_texture(emission_texture) {}

    DiffuseLight(const color& emission) : emission_texture(make_shared<SolidColor>(emission)) {}

    // One-sided: only the front face (the side the surface normal points to) emits.
    color emitted(const Ray& incoming, const HitRecord& record, float u, float v,
                  const point3f& point) const override
    {
        if (!record.front_face)
        {
            return color(0, 0, 0);
        }
        return emission_texture->value(u, v, point);
    }

    bool needs_uv() const override { return emission_texture->needs_uv(); }

private:
    shared_ptr<Texture> emission_texture;
};

} // namespace rt
