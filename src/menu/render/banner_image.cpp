#include "banner.hpp"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>

namespace veyron::ui {

static bool render_crop(const std::filesystem::path& path, int w, int h, std::uint8_t* pixels)
{
    using namespace Gdiplus;
    Bitmap source(path.c_str());
    GUID format{};
    if (source.GetLastStatus() != Ok || source.GetRawFormat(&format) != Ok || format != ImageFormatPNG)
        return false;

    const float sw = static_cast<float>(source.GetWidth());
    const float sh = static_cast<float>(source.GetHeight());
    if (sw <= 0 || sh <= 0 || sw * sh > 40'000'000)
        return false;

    const float scale = std::min(sw / w, sh / h);
    const float crop_w = w * scale;
    const float crop_h = h * scale;
    const float left = (sw - crop_w) * 0.5f;
    const float top = (sh - crop_h) * 0.42f;

    Bitmap target(w, h, w * 4, PixelFormat32bppARGB, pixels);
    Graphics graphics(&target);
    graphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    graphics.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    graphics.SetCompositingMode(CompositingModeSourceCopy);
    ImageAttributes edges;
    edges.SetWrapMode(WrapModeTileFlipXY);
    return graphics.DrawImage(&source, RectF(0, 0, static_cast<float>(w), static_cast<float>(h)),
                              left, top, crop_w, crop_h, UnitPixel, &edges) == Ok;
}

Banner::Banner(const std::filesystem::path& path) noexcept
{
    if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return;

    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token{};
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok)
        return;
    try {
        std::vector<std::uint8_t> bgra(pixel_width * pixel_height * 4);
        if (render_crop(path, pixel_width, pixel_height, bgra.data())) {
            for (size_t i = 0; i < bgra.size(); i += 4)
                std::swap(bgra[i], bgra[i + 2]);
            pixels.swap(bgra);
        }
    } catch (...) {
        
    }
    Gdiplus::GdiplusShutdown(token);
}

}
