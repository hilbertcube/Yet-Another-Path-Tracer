/**
 * @file isotropic.h
 * @brief Isotropic phase function for participating media: scatters uniformly in every direction
 *        with a textured albedo. Used as the material of a ConstantMedium.
 */

#pragma once

#include "rt/materials/material.h"

namespace rt
{

class Isotropic : public Material
{
public:
    Isotropic(const color& albedo) : albedo_texture(make_shared<SolidColor>(albedo)) {}

    Isotropic(shared_ptr<Texture> albedo_texture) : albedo_texture(albedo_texture) {}

    bool scatter(const Ray& incoming, const HitRecord& record,
                 ScatterRecord& scattering) const override
    {
        scattering.attenuation   = albedo_texture->value(record.u, record.v, record.point);
        scattering.direction_pdf = &scattering.sphere;
        scattering.is_specular   = false;
        return true;
    }

    float scattering_pdf(const Ray& incoming, const HitRecord& record,
                         const Ray& scattered) const override
    {
        return 1.0f / (4.0f * PI);
    }

    bool needs_uv() const override { return albedo_texture->needs_uv(); }

private:
    shared_ptr<Texture> albedo_texture;
};

} // namespace rt
