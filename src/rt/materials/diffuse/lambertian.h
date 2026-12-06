/**
 * @file lambertian.h
 * @brief Lambertian (ideal diffuse) material: scatters with a cosine-weighted pdf and an albedo
 *        that can be any texture.
 */

#pragma once

#include "rt/materials/material.h"

namespace rt
{

class Lambertian : public Material
{
private:
    shared_ptr<Texture> albedo_texture;

public:
    Lambertian(const color& albedo) : albedo_texture(make_shared<SolidColor>(albedo)) {}

    Lambertian(shared_ptr<Texture> albedo_texture) : albedo_texture(albedo_texture) {}

    bool scatter(const Ray& incoming, const HitRecord& record,
                 ScatterRecord& scattering) const override
    {
        scattering.attenuation   = albedo_texture->value(record.u, record.v, record.point);
        scattering.cosine        = CosinePdf(record.normal);
        scattering.direction_pdf = &scattering.cosine;
        scattering.is_specular   = false;
        return true;
    }

    float scattering_pdf(const Ray& incoming, const HitRecord& record,
                         const Ray& scattered) const override
    {
        // cos(theta) without building the normalized vector
        float projection = dot(record.normal, scattered.direction());
        if (projection <= 0.0f)
        {
            return 0.0f;
        }
        return projection / (scattered.direction().length() * PI);
    }

    bool needs_uv() const override { return albedo_texture->needs_uv(); }
};

} // namespace rt
