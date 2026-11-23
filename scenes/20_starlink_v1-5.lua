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
The sun in the frame, just past the array's upper-left edge, behind the satellite, so it
backlights it against the glare. It is the real 0.53 degrees across, which keeps the shadows
crisp, and a touch warm.
]]
local sun_distance = 10000
-- 7 degrees off the view's center, toward the upper left
local to_sun       = unit_vector(-toward_camera + math.tan(math.rad(7)) *
                                 (-0.55 * right + camera_up))
local sun_color    = vec(1.0, 0.94, 0.84)

--[[
The glare: the renderer has no bloom, so the sun is wrapped in 13 spheres of glowing haze,
from 1 to 15 degrees across, each 1.25 times the last (close steps, so no rings show). A line of sight picks up glow from every
sphere it crosses, more the nearer it passes the sun's center, so their sum fades smoothly
outward, about as 1 / angle^2.5: steeply, since even a faint glow shows plainly against black.
Each sphere blocks `blocks` of the light along the line through its middle, and its emission is
scaled to give that line `glow`.
]]
local shell_count, blocks = 13, 0.05
local sun_center          = sun_distance * to_sun
for k = 0, shell_count - 1 do
    local half_angle   = 0.5 * 1.25 ^ k
    local glow         = 3.2 * (0.5 / half_angle) ^ 2.5
    local shell_radius = sun_distance * math.tan(math.rad(half_angle))
    add(constant_medium{boundary = sphere{center = sun_center, radius = shell_radius},
                        density = -math.log(1 - blocks) / (2 * shell_radius),
                        phase = glowing_medium{albedo = {0, 0, 0},
                                               emission = (glow / blocks) * sun_color}})
end

-- The haze dims the sunlight that crosses them on its way in, so the sun is brightened to match
lights.sun{direction = to_sun, distance = sun_distance,
           color = 4.5 / (1 - blocks) ^ shell_count * sun_color}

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
