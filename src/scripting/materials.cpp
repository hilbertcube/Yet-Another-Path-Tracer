/**
 * @file materials.cpp
 * @brief Lua bindings for textures and materials: one function per class, named after it, that
 *        reads a table of settings and builds the object. Colors and textures are accepted
 *        interchangeably where a material takes an albedo.
 */

#include "scripting/binding.h"

namespace scripting::bindings
{

namespace
{

// An image multiplied by a color: with a black-and-white image, the white parts take the color
class TintedImage : public rt::Texture
{
public:
    TintedImage(shared_ptr<rt::Texture> image, const rt::color& tint) : image(image), tint(tint) {}

    rt::color value(float u, float v, const rt::point3f& point) const override
    {
        return tint * image->value(u, v, point);
    }

private:
    shared_ptr<rt::Texture> image;
    rt::color tint;
};

// A material whose `key` can be a color or a texture, made with the matching constructor
template <typename Material, typename... Extra>
shared_ptr<rt::Material> by_albedo(Settings& s, const char* key, Extra... extra)
{
    if (is_color(s.get(key)))
    {
        return make_shared<Material>(s.color(key), extra...);
    }
    return make_shared<Material>(s.texture(key), extra...);
}

template <typename Build>
void define_texture(sol::state& lua, const char* name, Build build)
{
    define(lua, name, [build](Settings& s) { return TextureHandle{build(s)}; });
}

template <typename Build>
void define_material(sol::state& lua, const char* name, Build build)
{
    define(lua, name, [name, build](Settings& s) { return MaterialHandle{build(s), name}; });
}

} // namespace

void register_materials(sol::state& lua)
{
    define_texture(lua, "checker_texture",
                   [](Settings& s) -> shared_ptr<rt::Texture>
                   {
                       return make_shared<rt::CheckerTexture>(s.number("scale"), s.texture("even"),
                                                              s.texture("odd"));
                   });
    define_texture(lua, "image_texture",
                   [](Settings& s)
                   {
                       shared_ptr<rt::Texture> image =
                           make_shared<rt::ImageTexture>(s.string("file").c_str());
                       if (s.has("tint")) // multiplies the image by a color
                       {
                           image = make_shared<TintedImage>(image, s.color("tint"));
                       }
                       return image;
                   });
    define_texture(lua, "tiled_texture",
                   [](Settings& s) -> shared_ptr<rt::Texture>
                   {
                       return make_shared<rt::TiledTexture>(
                           s.texture("texture"), s.number("repeat_u"), s.number("repeat_v"));
                   });
    define_texture(
        lua, "noise_texture", [](Settings& s) -> shared_ptr<rt::Texture>
        { return make_shared<rt::NoiseTexture>(s.number("scale"), s.number("frequency", 1.0f)); });

    define_material(lua, "lambertian",
                    [](Settings& s) { return by_albedo<rt::Lambertian>(s, "albedo"); });
    define_material(lua, "oren_nayar", [](Settings& s)
                    { return by_albedo<rt::OrenNayar>(s, "albedo", s.number("sigma")); });
    define_material(lua, "coated", [](Settings& s)
                    { return by_albedo<rt::Coated>(s, "albedo", s.number("coat_index", 1.5f)); });
    define_material(lua, "diffuse_light",
                    [](Settings& s) { return by_albedo<rt::DiffuseLight>(s, "emission"); });
    define_material(lua, "isotropic",
                    [](Settings& s) { return by_albedo<rt::Isotropic>(s, "albedo"); });
    define_material(lua, "velvet",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::Velvet>(s.color("albedo"), s.color("sheen"),
                                                       s.number("power", 3.0f),
                                                       s.number("strength", 1.0f));
                    });
    define_material(lua, "metal", [](Settings& s) -> shared_ptr<rt::Material>
                    { return make_shared<rt::Metal>(s.color("albedo"), s.number("fuzz", 0.0f)); });
    define_material(lua, "conductor",
                    [](Settings& s) -> shared_ptr<rt::Material> {
                        return make_shared<rt::Conductor>(s.color("reflectance"),
                                                          s.number("roughness", 0.0f));
                    });
    define_material(lua, "brushed_metal",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::BrushedMetal>(
                            s.color("reflectance"), s.number("roughness_along"),
                            s.number("roughness_across"), s.vector("axis", rt::vec3f(0, 1, 0)));
                    });
    define_material(lua, "metallic_roughness",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::MetallicRoughness>(
                            s.texture("base_color"), s.texture("metallic"), s.texture("roughness"));
                    });
    define_material(lua, "dielectrics", [](Settings& s) -> shared_ptr<rt::Material>
                    { return make_shared<rt::Dielectrics>(s.number("refraction_index")); });
    define_material(lua, "tinted_dielectric",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::TintedDielectric>(
                            s.number("refraction_index"), s.color("tint"), s.number("distance"));
                    });
    define_material(lua, "rough_dielectric",
                    [](Settings& s) -> shared_ptr<rt::Material> {
                        return make_shared<rt::RoughDielectric>(s.number("refraction_index"),
                                                                s.number("roughness"));
                    });
    define_material(lua, "dispersive_dielectric",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::DispersiveDielectric>(
                            s.number("red_index"), s.number("green_index"), s.number("blue_index"));
                    });
    define_material(lua, "iridescent",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::Iridescent>(
                            s.color("albedo"), s.number("thickness_nm", 480.0f),
                            s.number("film_index", 1.4f), s.number("coat_reflectance", 0.3f));
                    });
    define_material(lua, "bumped",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::Bumped>(
                            s.material("base"), s.number("feature_scale"), s.number("height"));
                    });
    define_material(lua, "cutout",
                    [](Settings& s) -> shared_ptr<rt::Material>
                    {
                        return make_shared<rt::Cutout>(s.material("base"), s.string("mask"),
                                                       s.number("threshold", 0.5f));
                    });
    define_material(lua, "mist", [](Settings& s) -> shared_ptr<rt::Material>
                    { return make_shared<rt::Mist>(s.color("albedo"), s.number("g")); });
    define_material(
        lua, "glowing_medium", [](Settings& s) -> shared_ptr<rt::Material>
        { return make_shared<rt::GlowingMedium>(s.color("albedo"), s.color("emission")); });
}

} // namespace scripting::bindings
