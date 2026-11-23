--[[
A Starlink v1.5 satellite against the stars, seen from above at an angle: the cell side of its
single long solar array, and the flat body at its foot. The model stays as stored
(6.4 units long, the array rising along +y from the body); the camera circles it instead.
]]

local lights = require "lights"

output "starlink.png"

-- The satellite with its own PBR maps (the normal map is not supported)
local function map(kind)
    return image_texture{file = "models/StarlinkV1.5/textures/starlink_" .. kind .. ".png"}
end
local satellite = add(model{file = "models/StarlinkV1.5/starlink.obj", loader = "textured",
                            material = metallic_roughness{base_color = map("BaseColor"),
                                                          metallic = map("Metallic"),
                                                          roughness = map("Checker_Roughness")}})
local low, high = satellite:bounds()
low, high       = vec(table.unpack(low)), vec(table.unpack(high))
local radius    = 0.5 * (high - low):length() -- of a sphere around the whole satellite
-- What the camera aims at: the middle of the satellite, so all of it is centered
local aim       = 0.5 * (low + high)

-- Where the camera looks from: `azimuth` around the satellite's long axis (y), and `elevation`
-- above the body, both in degrees. The array's cells face +z (azimuth 0), so a small azimuth
-- shows them, and 40 degrees up shows the body's top at the array's foot.
local azimuth, elevation = math.rad(20), math.rad(40)
local toward_camera = vec(math.cos(elevation) * math.sin(azimuth), math.sin(elevation),
                          math.cos(elevation) * math.cos(azimuth))
local right     = unit_vector(cross(vec(0, 1, 0), toward_camera))
local camera_up = cross(toward_camera, right)

-- Far enough back for the whole satellite, with a margin; the portrait frame suits its tall shape
local field_of_view = 30
local distance      = 1.15 * radius / math.tan(math.rad(field_of_view / 2))

--[[
The sun as it is above the atmosphere: white (nothing scatters out its blue), the real 0.53
degrees across, so shadows are crisp, and the only strong light. It rakes across from the right
and a little behind the camera, so the body's parts cast shadows instead of being lit flat.
]]
lights.sun{direction = unit_vector(0.6 * toward_camera + right + 0.5 * camera_up),
           color = {4.5, 4.45, 4.35}}

--[[
Earthshine: the only other light in orbit is sunlight off the Earth, from below the satellite
(the side its antennas face, -y). A big, dim blue-white panel stands for it, below and behind
the camera so the camera never sees it. The body is bare metal, which shows what it reflects,
so without this its shadowed side would be black.
]]
local far        = 3 * distance
local span       = 4 * far
local level_back = unit_vector(vec(toward_camera.x, 0, toward_camera.z))
local to_earth   = unit_vector(level_back - 0.6 * vec(0, 1, 0)) -- from the satellite
local across     = unit_vector(cross(vec(0, 1, 0), to_earth))
local along      = cross(to_earth, across)
lights.panel(aim + far * to_earth - 0.5 * span * (across + along), span * along, span * across,
             {0.20, 0.24, 0.30})

camera{
    aspect_ratio = "1:1",
    image_width = 1440,
    samples_per_pixel = 500,
    max_depth = 50,
    -- Solar System Scope's 8k stars, faint: exposed for a sunlit satellite, a real camera barely
    -- sees them
    sky = sky_image{file = "texture/8k_stars_milky_way.jpg", strength = 0.8, rotation_degrees = 90},
    field_of_view = field_of_view,
    look_from = aim + distance * toward_camera,
    look_at = aim,
}
