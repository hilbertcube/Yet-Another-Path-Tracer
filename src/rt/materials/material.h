/**
 * @file material.h
 * @brief Base class for all materials: scatter, emission, the scattering pdf for MIS, and cut-out
 *        masks. Also defines ScatterRecord, which holds the attenuation and either a specular ray
 *        or a pdf built in place without heap allocation.
 */

#pragma once

#include <cstddef>
#include <new>
#include <utility>

#include "rt/geometry/hittable.h"
#include "rt/materials/textures/texture.h"
#include "rt/materials/common/pdf.h"
#include "rt/math/vector.h"

namespace rt
{

// Result of scattering. direction_pdf points at one of the members below (no heap allocation
// per bounce), so a record must not be copied.
class ScatterRecord
{
public:
    color attenuation;
    const Pdf* direction_pdf = nullptr; // null when is_specular
    bool is_specular         = false;
    Ray specular_ray; // used when is_specular

    // Storage for the pdfs materials can pick from
    CosinePdf cosine;
    SpherePdf sphere;

    /*
     * Space for the less common pdfs (rough metals, anisotropic media). It is left uninitialized,
     * so it costs nothing on the common paths: a material that needs one builds it here with
     * emplace and points direction_pdf at the result.
     */
    template <typename Pdf, typename... Arguments>
    const Pdf* emplace(Arguments&&... arguments)
    {
        static_assert(sizeof(Pdf) <= sizeof(rare_pdf_storage), "grow rare_pdf_storage");
        static_assert(alignof(Pdf) <= alignof(std::max_align_t), "pdf is over-aligned");
        return new (rare_pdf_storage) Pdf(std::forward<Arguments>(arguments)...);
    }

    ScatterRecord()                                = default;
    ScatterRecord(const ScatterRecord&)            = delete;
    ScatterRecord& operator=(const ScatterRecord&) = delete;

private:
    alignas(std::max_align_t) unsigned char rare_pdf_storage[96];
};

class Material
{
public:
    Material()          = default;
    virtual ~Material() = default;

    /*
     * Decides how `incoming` scatters at `record`: fills `scattering` with the attenuation and
     * either a pdf to sample the new direction from or (is_specular) a fixed ray. Returns false
     * if the ray is absorbed.
     */
    virtual bool scatter(const Ray& incoming, const HitRecord& record,
                         ScatterRecord& scattering) const
    {
        return false;
    }

    // Light the surface emits at the hit point; black by default.
    virtual color emitted(const Ray& incoming, const HitRecord& record, float u, float v,
                          const point3f& point) const
    {
        return color(0, 0, 0);
    }

    /// @brief True where the surface is cut away at (u, v); textured triangles then report no hit.
    virtual bool masked_out(float u, float v) const { return false; }

    /// @brief Whether scatter() or emitted() read the hit's (u, v) texture coordinates.
    /// Objects can skip computing them when not; the default is the safe answer.
    virtual bool needs_uv() const { return true; }

    /// @brief The material's true scattering density for `scattered` (BRDF * cosine).
    virtual float scattering_pdf(const Ray& incoming, const HitRecord& record,
                                 const Ray& scattered) const
    {
        return 0.0f;
    }
};

} // namespace rt
