#include "screen.hpp"

#include "menu/render/card.hpp"
#include "menu/render/symbols.hpp"
#include "preview/store/pictures.hpp"
#include "preview/store/store.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

namespace screens {

std::filesystem::path banner_path;
bool real_photos = false;

void check(bool valid, const char* message)
{
    if (!valid) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}

static Color rgba(float r, float g, float b, float a)
{
    const auto byte = [](float v) { return static_cast<BYTE>(std::lround(255 * v)); };
    return Color(byte(a), byte(r), byte(g), byte(b));
}

vise_draw_api_v1 renderer(Frame& frame)
{
    vise_draw_api_v1 api{};
    api.ctx = &frame;
    api.size = sizeof(api);
    api.viewport_width = frame.width;
    api.viewport_height = frame.height;
    api.create_canvas = [](void* ctx, unsigned w, unsigned h) {
        auto& f = *static_cast<Frame*>(ctx);
        check(w && h && w <= 1024 && h <= 1024, "Invalid canvas size");
        if (f.canvases.size() + f.others >= live_canvas_limit)
            return 0u;
        const unsigned id = f.next_canvas++;
        f.canvases[id] = {w, h};
        f.peak = std::max(f.peak, f.canvases.size());
        ++f.created;
        if (w >= 384 && w * 88 == h * 384) {
            check(!f.banner, "Second banner canvas");
            f.banner = id;
        }
        if (w == preview::Frame::width && h == preview::Frame::height) {
            check(!f.photo, "Second photo canvas");
            f.photo = id;
        }
        return id;
    };
    api.update_canvas = [](void* ctx, unsigned id, const BYTE* data, size_t length, unsigned stride) {
        auto& f = *static_cast<Frame*>(ctx);
        check(f.canvases.count(id) == 1, "Upload to unknown canvas");
        auto& canvas = f.canvases[id];
        check(stride == canvas.width * 4 && length == stride * canvas.height, "Invalid RGBA upload");
        if (id == f.banner)
            ++f.uploads;
        if (f.reject_upload)
            return 0;
        canvas.pixels.assign(data, data + length);
        for (size_t i = 0; i < length; i += 4)
            std::swap(canvas.pixels[i], canvas.pixels[i + 2]);
        return 1;
    };
    api.draw_canvas = [](void* ctx, unsigned id, float x, float y, float w, float h, float r, float g, float b,
                         float a) {
        auto& f = *static_cast<Frame*>(ctx);
        check(f.canvases.count(id) == 1, "Drawing an unknown canvas");
        RectF shown(x, y, w, h);
        if (!f.clip_stack.empty() && !RectF::Intersect(shown, shown, f.clip_stack.back()))
            shown = {};
        if (shown.Width > 0 && shown.Height > 0)
            f.bounds(shown.X, shown.Y, shown.Width, shown.Height);
        const bool picture = id == f.banner || id == f.photo;
        if (picture) {
            ++(id == f.banner ? f.draws : f.photo_draws);
        } else {
            const auto& canvas = f.canvases[id];
            check(x == std::round(x) && y == std::round(y) && w == canvas.width && h == canvas.height,
                  "Text is not pixel aligned");
            ++f.labels;
        }
        f.record([&f, id, x, y, w, h, r, g, b, a, picture] {
            const auto found = f.canvases.find(id);
            if (found == f.canvases.end())
                return;
            auto& canvas = found->second;
            check(!canvas.pixels.empty(), "Missing canvas upload");
            Bitmap bitmap(canvas.width, canvas.height, canvas.width * 4, PixelFormat32bppARGB, canvas.pixels.data());
            if (picture) {
                check(f.graphics.DrawImage(&bitmap, x, y, w, h) == Ok, "Canvas drawing failed");
                return;
            }
            ColorMatrix tint{{{r, 0, 0, 0, 0}, {0, g, 0, 0, 0}, {0, 0, b, 0, 0}, {0, 0, 0, a, 0}, {0, 0, 0, 0, 1}}};
            ImageAttributes attributes;
            attributes.SetColorMatrix(&tint);
            const auto mode = f.graphics.GetPixelOffsetMode();
            const auto sampling = f.graphics.GetInterpolationMode();
            f.graphics.SetPixelOffsetMode(PixelOffsetModeHalf);
            f.graphics.SetInterpolationMode(InterpolationModeNearestNeighbor);
            const Rect area(static_cast<INT>(x), static_cast<INT>(y), static_cast<INT>(w), static_cast<INT>(h));
            check(f.graphics.DrawImage(&bitmap, area, 0, 0, area.Width, area.Height, UnitPixel, &attributes) == Ok,
                  "Text drawing failed");
            f.graphics.SetPixelOffsetMode(mode);
            f.graphics.SetInterpolationMode(sampling);
        });
        return 1;
    };
    api.destroy_canvas = [](void* ctx, unsigned id) {
        auto& f = *static_cast<Frame*>(ctx);
        check(f.canvases.erase(id) == 1, "Double canvas release");
        if (id == f.banner)
            f.banner = 0;
        if (id == f.photo)
            f.photo = 0;
    };
    api.draw_rect = [](void* ctx, float x, float y, float w, float h, float r, float g, float b, float a, float radius) {
        auto& f = *static_cast<Frame*>(ctx);
        f.bounds(x, y, w, h);
        f.record([&f, x, y, w, h, r, g, b, a, radius] {
            SolidBrush brush(rgba(r, g, b, a));
            const float corner = std::min(radius, std::min(w, h) / 2);
            if (corner <= 0) {
                f.graphics.FillRectangle(&brush, x, y, w, h);
                return;
            }
            const float d = 2 * corner;
            GraphicsPath shape;
            shape.AddArc(x, y, d, d, 180, 90);
            shape.AddArc(x + w - d, y, d, d, 270, 90);
            shape.AddArc(x + w - d, y + h - d, d, d, 0, 90);
            shape.AddArc(x, y + h - d, d, d, 90, 90);
            shape.CloseFigure();
            f.graphics.FillPath(&brush, &shape);
        });
    };
    api.draw_line = [](void* ctx, float x, float y, float u, float v, float r, float g, float b, float a, float thickness) {
        auto& f = *static_cast<Frame*>(ctx);
        f.bounds(x, y);
        f.bounds(u, v);
        --f.primitives;
        f.record([&f, x, y, u, v, r, g, b, a, thickness] {
            Pen pen(rgba(r, g, b, a), thickness);
            f.graphics.DrawLine(&pen, x, y, u, v);
        });
    };
    api.draw_rect_gradient = [](void* ctx, float x, float y, float w, float h, float r, float g, float b, float a,
                                float r2, float g2, float b2, float a2, int direction) {
        auto& f = *static_cast<Frame*>(ctx);
        f.bounds(x, y, w, h);
        f.record([&f, x, y, w, h, r, g, b, a, r2, g2, b2, a2, direction] {
            LinearGradientBrush brush(RectF(x, y, w, h), rgba(r,g,b,a), rgba(r2,g2,b2,a2),
                                      direction ? LinearGradientModeVertical : LinearGradientModeHorizontal);
            brush.SetWrapMode(WrapModeTileFlipXY);
            f.graphics.FillRectangle(&brush, x, y, w, h);
        });
    };
    api.draw_text_px = [](void* ctx, float x, float y, vise_str_view_t text, float size, int weight,
                          float r, float g, float b, float a, int align) {
        auto& f = *static_cast<Frame*>(ctx);
        std::wstring label(text.data, text.data + text.len);
        const bool bold = weight == VISE_TEXT_WEIGHT_BOLD;
        const auto placement = align == VISE_TEXT_ALIGN_LEFT     ? StringAlignmentNear
                               : align == VISE_TEXT_ALIGN_CENTER ? StringAlignmentCenter
                                                                 : StringAlignmentFar;
        const PointF anchor(x, y + size / 2);
        {
            Font font(bold ? L"Segoe UI" : L"Segoe UI Semibold", size * 0.88f, bold ? FontStyleBold : FontStyleRegular,
                      UnitPixel);
            StringFormat format(StringFormat::GenericTypographic());
            format.SetLineAlignment(StringAlignmentCenter);
            format.SetAlignment(placement);
            RectF bounds;
            f.graphics.MeasureString(label.c_str(), -1, &font, anchor, &format, &bounds);
            f.bounds(bounds.X, bounds.Y, bounds.Width, bounds.Height);
        }
        f.record([&f, label, bold, size, anchor, placement, r, g, b, a] {
            Font font(bold ? L"Segoe UI" : L"Segoe UI Semibold", size * 0.88f, bold ? FontStyleBold : FontStyleRegular,
                      UnitPixel);
            SolidBrush brush(rgba(r, g, b, a));
            StringFormat format(StringFormat::GenericTypographic());
            format.SetLineAlignment(StringAlignmentCenter);
            format.SetAlignment(placement);
            f.graphics.DrawString(label.c_str(), -1, &font, anchor, &format, &brush);
        });
        ++f.labels;
        ++f.fallback_labels;
    };
    api.push_clip_rect = [](void* ctx, float x, float y, float w, float h) {
        auto& f = *static_cast<Frame*>(ctx);
        RectF clip(x, y, w, h);
        if (!f.clip_stack.empty() && !RectF::Intersect(clip, clip, f.clip_stack.back()))
            clip = {};
        f.clip_stack.push_back(clip);
        ++f.clips;
    };
    api.pop_clip_rect = [](void* ctx) {
        auto& f = *static_cast<Frame*>(ctx);
        check(!f.clip_stack.empty(), "Clip rect popped twice");
        f.clip_stack.pop_back();
        --f.clips;
    };
    return api;
}

void render(Overlay& overlay, const vise_draw_api_v1& api, Frame& frame, const Menu& menu, std::uint64_t now)
{
    overlay.draw(api, menu, now);
    frame.present();
}

preview::Source photo_source()
{
    if (real_photos)
        return preview::game_store({});
    preview::Source source;
    source.open = [](std::string& found) {
        found = "synthetic photos";
        return true;
    };
    source.load = [](std::uint64_t key, preview::Frame& frame) {
        frame.rgba.resize(std::size_t{preview::Frame::width} * preview::Frame::height * 4);
        for (unsigned y = 0; y < preview::Frame::height; ++y) {
            for (unsigned x = 0; x < preview::Frame::width; ++x) {
                auto* pixel = &frame.rgba[(std::size_t{y} * preview::Frame::width + x) * 4];
                const bool body = y > 120 && y < 200 && x > 90 && x < 420 && (y > 150 || (x > 170 && x < 350));
                pixel[0] = static_cast<BYTE>(body ? 40 + key % 160 : 30 + y / 4);
                pixel[1] = static_cast<BYTE>(body ? 30 : 34 + y / 5);
                pixel[2] = static_cast<BYTE>(body ? 70 : 60 + y / 3);
                pixel[3] = 255;
            }
        }
        return true;
    };
    return source;
}

bool shows_card(const Menu& menu)
{
    const auto* car = catalog::vehicle(menu.selected().vehicle);
    return car && menu.preferences.photos && preview::car_picture(car->hash);
}

bool shows_colors(const Menu& menu)
{
    return menu.page().kind == PageKind::paint || menu.page().kind == PageKind::mix;
}

Screen draw_screen(float width, float height, const Menu& menu, bool bright, bool photos)
{
    const auto scale = std::min(width / 1600.f, height / 1080.f) * menu.preferences.scale / 100.f;
    const bool card = photos && shows_card(menu);
    const bool wide = card || shows_colors(menu);
    const auto w = static_cast<int>(std::ceil((wide ? 2 * 384 + ui::card_gap : 384) * scale)) + 48;
    const auto note = menu.has_note() ? ui::tool_note_height : 0;
    const auto h = static_cast<int>(std::ceil((192 + 48 * menu.visible_rows() + note) * scale)) + 48;
    auto image = std::make_unique<Bitmap>(w, h);
    Graphics graphics(image.get());
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    LinearGradientBrush scene(Rect(0, 0, w, h), bright ? Color(218, 228, 236) : Color(10, 14, 30),
                              bright ? Color(255, 215, 164) : Color(58, 46, 78), 60.f);
    Frame frame{graphics, width, height};
    frame.right = wide ? 0.62f : 0.34f;
    auto api = renderer(frame);
    const float left = 24 - std::round(width * 0.025f);
    const float top = 24 - std::round(height * 0.13f);
    graphics.TranslateTransform(left, top);
    auto overlay = photos ? Overlay(banner_path, photo_source()) : Overlay(banner_path);
    render(overlay, api, frame, menu, 10);
    check(frame.clips == 0 && frame.labels >= 4, "Invalid opening frame");
    check(!frame.photo_draws, "Photo shown before it settled");
    int opening_draws = 1;
    for (int i = 0; card && !frame.photo_draws && i < 400; ++i, ++opening_draws) {
        render(overlay, api, frame, menu, 150 + i);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(card == (frame.photo_draws > 0), card ? "Photo card never appeared" : "Photo card on a page without cars");
    graphics.ResetTransform();
    graphics.FillRectangle(&scene, 0, 0, w, h);
    graphics.TranslateTransform(left, top);
    frame.labels = 0;
    frame.fallback_labels = 0;
    frame.primitives = 0;
    const int created = frame.created;
    render(overlay, api, frame, menu, 1000);
    const int draw_calls = frame.primitives;
    check(frame.clips == 0 && frame.labels >= 4, "Invalid settled frame");
    check(!frame.fallback_labels, "Text fell back to the default font");
    check(frame.created == created, "Labels were not cached between frames");
    check(frame.peak <= 4, "Veyron used more than four canvases");

    if (!banner_path.empty())
        check(frame.uploads == 1 && frame.draws == opening_draws + 1, "Banner should be uploaded once per opening");
    overlay.hide(api);
    check(frame.canvases.empty(), "Canvases were not released");
    return {std::move(image), draw_calls};
}

void snapshot(float width, float height, const Menu& menu, const wchar_t* name, bool bright)
{
    const auto screen = draw_screen(width, height, menu, bright, true);
    std::printf("%ls: %d HUD draw calls\n", name, screen.draw_calls);
    check(screen.image->Save(name, &png) == Ok, "Preview save failed");
}

}
