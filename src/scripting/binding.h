/**
 * @file binding.h
 * @brief Shared declarations for the Lua bindings (sol2): the handles scripts hold for textures,
 *        materials, shapes and skies, the scene being built, and the settings reader that checks a
 *        script's tables and reports mistakes.
 */

#pragma once

#include <set>
#include <string>

#include <sol/sol.hpp>

#include "rt/ray_tracer.h"
#include "rt/render/sky.h"

/*
 * The renderer as Lua sees it, through sol2. Scripts make textures, materials, shapes and skies
 * by calling functions with a table of settings, like sphere{center = ..., radius = ...}; each
 * area of the API registers its functions in its own file.
 */
namespace scripting::bindings
{

using rt::make_shared;
using rt::shared_ptr;

// What scripts hold. Each remembers the function that made it, for messages.
struct TextureHandle
{
    shared_ptr<rt::Texture> texture;
};

struct MaterialHandle
{
    shared_ptr<rt::Material> material;
    std::string type;
};

struct ShapeHandle
{
    shared_ptr<rt::Hittable> shape;
    std::string type;
    shared_ptr<rt::HittableList> mesh; // a model's triangles where they stand, for its queries
};

struct SkyHandle
{
    shared_ptr<const rt::SkyImage> sky;
};

// The scene a script is building
struct SceneState
{
    rt::HittableList world;
    rt::LightList lights;
    rt::Camera camera;
    bool has_camera = false;
    std::string output;
};

// Values from Lua. Each throws a std::runtime_error naming `what`, e.g. `sphere: "radius"`, for a
// value of the wrong kind; sol2 reports it at the script's line.
std::string describe(const sol::object& value); // "a number", "a material (lambertian)"
bool is_vector(const sol::object& value);
bool is_color(const sol::object& value);
float to_number(const sol::object& value, const std::string& what);
rt::vec3f to_vector(const sol::object& value, const std::string& what);   // {x, y, z}
rt::color to_color(const sol::object& value, const std::string& what);    // {r, g, b}, or a grey
shared_ptr<rt::Texture> to_texture(const sol::object& value, const std::string& what); // or a color
shared_ptr<rt::Material> to_material(const sol::object& value, const std::string& what); // or nil
ShapeHandle& to_shape(const sol::object& value, const std::string& what);

// A vector for scripts: a {x, y, z} table with the vector metatable, so it has arithmetic
sol::table make_vector(sol::state_view lua, const rt::vec3f& value);

/*
 * The table of settings a function takes. Each getter reads one key; finish() reports keys nobody
 * read, so a misspelled one is an error, and a missing key suggests a near spelling.
 */
class Settings
{
public:
    Settings(const sol::object& table, std::string function);

    sol::object get(const char* key); // nil if not set
    sol::object required(const char* key);
    bool has(const char* key) { return get(key) != sol::lua_nil; }
    std::string what(const char* key) const { return function + ": \"" + key + "\""; }

    float number(const char* key) { return to_number(required(key), what(key)); }
    float number(const char* key, float fallback);
    int integer(const char* key, int fallback);
    bool boolean(const char* key, bool fallback);
    std::string string(const char* key);
    rt::vec3f vector(const char* key) { return to_vector(required(key), what(key)); }
    rt::vec3f vector(const char* key, const rt::vec3f& fallback);
    rt::color color(const char* key) { return to_color(required(key), what(key)); }

    shared_ptr<rt::Texture> texture(const char* key)
    {
        return to_texture(required(key), what(key));
    }

    shared_ptr<rt::Material> material(const char* key)
    {
        return to_material(required(key), what(key));
    }

    shared_ptr<rt::Material> optional_material(const char* key)
    {
        return to_material(get(key), what(key));
    }

    void finish();

private:
    sol::table table;
    std::string function;
    std::set<std::string> read;
};

// Register the function `name`, taking a table of settings that `build` turns into what it returns
template <typename Build>
void define(sol::state& lua, const std::string& name, Build build)
{
    lua.set_function(name,
                     [name, build](const sol::object& table)
                     {
                         Settings s(table, name);
                         auto result = build(s);
                         s.finish();
                         return result;
                     });
}

// Each area of the API puts its functions in Lua's globals
void register_materials(sol::state& lua); // textures and materials
void register_shapes(sol::state& lua);    // shapes and models
void register_scene(sol::state& lua, SceneState& scene);

// Lua code run before the script: vectors, and placed() (prelude.cpp)
extern const char* const PRELUDE;

} // namespace scripting::bindings
