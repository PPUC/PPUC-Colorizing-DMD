#include "vpx/TextureImage.h"

#include <algorithm>
#include <cstdint>

namespace colorizing::vpx {

std::size_t textureBytesPerPixel(VPXTextureFormat format)
{
    switch (format) {
        case VPXTEXFMT_sRGB565:
            return 2;
        case VPXTEXFMT_sRGB8:
            return 3;
        case VPXTEXFMT_BW32F:
        case VPXTEXFMT_sRGBA8:
        case VPXTEXFMT_sBGRA8:
            return 4;
    }
    return 0;
}

QImage textureImage(VPXTextureFormat format, int width, int height, const void* pixels)
{
    if (format == VPXTEXFMT_BW32F) {
        QImage gray(width, height, QImage::Format_Grayscale8);
        const auto* values = static_cast<const float*>(pixels);
        for (int y = 0; y < height; ++y) {
            uchar* line = gray.scanLine(y);
            for (int x = 0; x < width; ++x) {
                const float value = values[static_cast<std::size_t>(y) * width + x];
                line[x] = static_cast<uchar>(std::clamp(value, 0.0f, 1.0f) * 255.0f);
            }
        }
        return gray;
    }
    QImage::Format qtFormat = QImage::Format_Invalid;
    switch (format) {
        case VPXTEXFMT_sRGB565:
            qtFormat = QImage::Format_RGB16;
            break;
        case VPXTEXFMT_sRGB8:
            qtFormat = QImage::Format_RGB888;
            break;
        case VPXTEXFMT_sRGBA8:
            qtFormat = QImage::Format_RGBA8888;
            break;
        case VPXTEXFMT_sBGRA8:
            // Qt's 0xAARRGGBB, which is b,g,r,a in the memory of the little endian machines the
            // editor runs on.
            qtFormat = QImage::Format_ARGB32;
            break;
        case VPXTEXFMT_BW32F:
            break;
    }
    if (qtFormat == QImage::Format_Invalid) {
        return {};
    }
    const auto lineBytes = static_cast<qsizetype>(width * textureBytesPerPixel(format));
    return QImage(static_cast<const uchar*>(pixels), width, height, lineBytes, qtFormat).copy();
}

}  // namespace colorizing::vpx
