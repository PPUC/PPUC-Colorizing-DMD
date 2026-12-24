#pragma once

#include <cstddef>

#include <QImage>

#include "plugins/VPXPlugin.h"

namespace colorizing::vpx {

// Bytes per pixel of a texture format of the VPX plugin API; 0 for one this editor does not know.
std::size_t textureBytesPerPixel(VPXTextureFormat format);

// The picture of a texture's packed pixels, as a plugin hands them to UpdateTexture. Null for a
// format this editor does not know.
QImage textureImage(VPXTextureFormat format, int width, int height, const void* pixels);

}  // namespace colorizing::vpx
