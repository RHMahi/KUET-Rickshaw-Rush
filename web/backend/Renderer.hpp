// WebGL 2 renderer shared by the web versions of sf::RenderTarget,
// sf::Texture and sf::Window. Draws are collected into one batch and sent to
// the GPU only when the texture, blend mode or view changes.
#pragma once

#include <GLES3/gl3.h>

namespace web
{
// Creates the canvas context on first use. Safe to call repeatedly.
void ensureContext();

// Sends all collected triangles to the GPU. Must be called before anything
// that changes GL state or a texture the batch may be using.
void flush();

// Physical canvas pixels per game pixel (above 1 on high-density screens).
float pixelRatio();
void setPixelRatio(float ratio);
} // namespace web
