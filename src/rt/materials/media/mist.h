/**
 * @file mist.h
 * @brief Henyey-Greenstein phase function for media that scatter mostly forward or backward, such
 *        as mist, clouds, smoke and steam. With g > 0 the medium glows when lit from behind.
 */

#pragma once

#include "rt/materials/material.h"

namespace rt
{

/*
 * A scattering medium whose scattering favors one direction (mist, clouds, smoke, steam):
 * g > 0 scatters mostly forward, which makes it glow when lit from behind. Use it as the phase
 * function of a ConstantMedium.
 */
class Mist : public Material
{
public:
    Mist(const color& albedo, float g) : albedo_texture(make_shared<SolidColor>(albedo)), g(g) {}

    bool scatter(const Ray& incoming, const HitRecord& record,
                 ScatterRecord& scattering) const override
    {
        scattering.attenuation = albedo_texture->value(record.u, record.v, record.point);
        scattering.direction_pdf =
            scattering.emplace<HenyeyGreensteinPdf>(unit_vector(incoming.direction()), g);
        scattering.is_specular = false;
        return true;
    }

    float scattering_pdf(const Ray& incoming, const HitRecord& record,
                         const Ray& scattered) const override
    {
        return henyey_greenstein(
            dot(unit_vector(incoming.direction()), unit_vector(scattered.direction())), g);
    }

    bool needs_uv() const override { return false; }

private:
    shared_ptr<Texture> albedo_texture;
    float g;
};

} // namespace rt
