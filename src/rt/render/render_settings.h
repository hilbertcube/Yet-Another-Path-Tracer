/**
 * @file render_settings.h
 * @brief Render options set once from the command line (samples per pixel, width, denoising) and
 *        read by the camera, so scenes don't need to know about them.
 */

#pragma once

namespace rt
{

/*
 * Options that apply to every render, set once from the command line (see main). The scenes
 * don't know about them: Camera reads them when it renders.
 */
struct RenderSettings
{
    bool denoise = false; // clean the image with Intel Open Image Denoise after rendering
    int samples  = 0;     // samples per pixel for every scene; 0 keeps each scene's own
    int width    = 0;     // image width for every scene, keeping its aspect; 0 keeps its own
};

inline RenderSettings& global_render_settings()
{
    static RenderSettings settings;
    return settings;
}

} // namespace rt
