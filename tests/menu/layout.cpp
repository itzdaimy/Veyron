#include "menu/overlay.hpp"
#include "menu/render/symbols.hpp"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace {

using namespace Gdiplus;
using namespace veyron;

constexpr CLSID png{0x557cf406, 0x1a04, 0x11d3, {0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
std::filesystem::path banner_path;

void check(bool valid, const char* message)
{
    if (!valid) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}

Color rgba(float r, float g, float b, float a)
{
    const auto byte = [](float v) { return static_cast<BYTE>(std::lround(255 * v)); };
    return Color(byte(a), byte(r), byte(g), byte(b));
}

struct Canvas {
    unsigned width = 0, height = 0;
    std::vector<BYTE> pixels;
};

struct Frame {
    Graphics& graphics;
    float width, height;
    int clips = 0;
    int labels = 0;
    int fallback_labels = 0;
    int primitives = 0;
    std::map<unsigned, Canvas> canvases;
    unsigned next_canvas = 1;
    unsigned banner = 0;
    int created = 0;
    int uploads = 0, draws = 0;
    bool reject_upload = false;

    void bounds(float x, float y, float w = 0, float h = 0)
    {
        ++primitives;
        check(x >= 0 && y > height * 0.11f && x + w < width * 0.34f && y + h < height * 0.63f,
              "Drawing outside panel safe area");
    }
};

vise_draw_api_v1 renderer(Frame& frame)
{
    vise_draw_api_v1 api{};
    api.ctx = &frame;
    api.size = sizeof(api);
    api.viewport_width = frame.width;
    api.viewport_height = frame.height;
    api.create_canvas = [](void* ctx, unsigned w, unsigned h) {
        auto& f = *static_cast<Frame*>(ctx);
        check(w && h && w <= 2048 && h <= 1024, "Invalid canvas size");
        const unsigned id = f.next_canvas++;
        f.canvases[id] = {w, h};
        ++f.created;
        if (w >= 384 && w * 88 == h * 384) {
            check(!f.banner, "Second banner canvas");
            f.banner = id;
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
        f.bounds(x, y, w, h);
        check(f.canvases.count(id) == 1 && !f.canvases[id].pixels.empty(), "Missing canvas upload");
        auto& canvas = f.canvases[id];
        Bitmap bitmap(canvas.width, canvas.height, canvas.width * 4, PixelFormat32bppARGB, canvas.pixels.data());
        if (id == f.banner) {
            check(f.graphics.DrawImage(&bitmap, x, y, w, h) == Ok, "Banner drawing failed");
            ++f.draws;
            return 1;
        }
        check(x == std::round(x) && y == std::round(y) && w == canvas.width && h == canvas.height,
              "Text is not pixel aligned");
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
        ++f.labels;
        return 1;
    };
    api.destroy_canvas = [](void* ctx, unsigned id) {
        auto& f = *static_cast<Frame*>(ctx);
        check(f.canvases.erase(id) == 1, "Double canvas release");
        if (id == f.banner)
            f.banner = 0;
    };
    api.draw_rect = [](void* ctx, float x, float y, float w, float h, float r, float g, float b, float a, float radius) {
        auto& f = *static_cast<Frame*>(ctx);
        f.bounds(x, y, w, h);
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
    };
    api.draw_line = [](void* ctx, float x, float y, float u, float v, float r, float g, float b, float a, float thickness) {
        auto& f = *static_cast<Frame*>(ctx);
        f.bounds(x, y);
        f.bounds(u, v);
        --f.primitives;
        Pen pen(rgba(r, g, b, a), thickness);
        f.graphics.DrawLine(&pen, x, y, u, v);
    };
    api.draw_rect_gradient = [](void* ctx, float x, float y, float w, float h, float r, float g, float b, float a,
                                float r2, float g2, float b2, float a2, int direction) {
        auto& f = *static_cast<Frame*>(ctx);
        f.bounds(x, y, w, h);
        LinearGradientBrush brush(RectF(x, y, w, h), rgba(r,g,b,a), rgba(r2,g2,b2,a2),
                                  direction ? LinearGradientModeVertical : LinearGradientModeHorizontal);
        brush.SetWrapMode(WrapModeTileFlipXY);
        f.graphics.FillRectangle(&brush, x, y, w, h);
    };
    api.draw_text_px = [](void* ctx, float x, float y, vise_str_view_t text, float size, int weight,
                          float r, float g, float b, float a, int align) {
        auto& f = *static_cast<Frame*>(ctx);
        std::wstring label(text.data, text.data + text.len);
        Font font(weight == VISE_TEXT_WEIGHT_BOLD ? L"Segoe UI" : L"Segoe UI Semibold",
                  size * 0.88f, weight == VISE_TEXT_WEIGHT_BOLD ? FontStyleBold : FontStyleRegular, UnitPixel);
        SolidBrush brush(rgba(r,g,b,a));
        StringFormat format(StringFormat::GenericTypographic());
        format.SetLineAlignment(StringAlignmentCenter);
        format.SetAlignment(align == VISE_TEXT_ALIGN_LEFT ? StringAlignmentNear :
                            align == VISE_TEXT_ALIGN_CENTER ? StringAlignmentCenter : StringAlignmentFar);
        const PointF anchor(x, y + size / 2);
        RectF bounds;
        f.graphics.MeasureString(label.c_str(), -1, &font, anchor, &format, &bounds);
        f.bounds(bounds.X, bounds.Y, bounds.Width, bounds.Height);
        f.graphics.DrawString(label.c_str(), -1, &font, anchor, &format, &brush);
        ++f.labels;
        ++f.fallback_labels;
    };
    api.push_clip_rect = [](void* ctx, float x, float y, float w, float h) {
        auto& f = *static_cast<Frame*>(ctx);
        f.graphics.SetClip(RectF(x, y, w, h));
        ++f.clips;
    };
    api.pop_clip_rect = [](void* ctx) {
        auto& f = *static_cast<Frame*>(ctx);
        f.graphics.ResetClip();
        --f.clips;
    };
    return api;
}

void preview(float width, float height, Menu menu, const wchar_t* name, bool bright)
{
    const auto scale = std::min(width / 1600.f, height / 1080.f) * menu.preferences.scale / 100.f;
    const auto w = static_cast<int>(std::ceil(384 * scale)) + 48;
    const auto note = menu.has_note() ? ui::tool_note_height : 0;
    const auto h = static_cast<int>(std::ceil((192 + 48 * menu.visible_rows() + note) * scale)) + 48;
    Bitmap image(w, h);
    Graphics graphics(&image);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    LinearGradientBrush scene(Rect(0, 0, w, h), bright ? Color(218, 228, 236) : Color(10, 14, 30),
                              bright ? Color(255, 215, 164) : Color(58, 46, 78), 60.f);
    Frame frame{graphics, width, height};
    auto api = renderer(frame);
    const float left = 24 - std::round(width * 0.025f);
    const float top = 24 - std::round(height * 0.13f);
    graphics.TranslateTransform(left, top);
    Overlay overlay(banner_path);
    overlay.draw(api, menu, 10);
    check(frame.clips == 0 && frame.labels >= 4, "Invalid opening frame");
    graphics.ResetTransform();
    graphics.FillRectangle(&scene, 0, 0, w, h);
    graphics.TranslateTransform(left, top);
    frame.labels = 0;
    frame.fallback_labels = 0;
    frame.primitives = 0;
    const int created = frame.created;
    overlay.draw(api, menu, 200);
    std::printf("%ls: %d HUD draw calls\n", name, frame.primitives);
    check(frame.clips == 0 && frame.labels >= 4, "Invalid settled frame");
    check(!frame.fallback_labels, "Text fell back to the default font");
    check(frame.created == created, "Labels were not cached between frames");

    if (!banner_path.empty())
        check(frame.uploads == 1 && frame.draws == 2, "Banner should be uploaded once per opening");
    overlay.hide(api);
    check(frame.canvases.empty(), "Canvases were not released");
    check(image.Save(name, &png) == Ok, "Preview save failed");
}

void icon_sheet()
{
    constexpr int count = static_cast<int>(Icon::save) + 1;
    Bitmap image(count * 72 + 24, 96);
    Graphics graphics(&image);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    SolidBrush background(Color(255, 44, 34, 60));
    graphics.FillRectangle(&background, 0, 0, static_cast<INT>(image.GetWidth()), 96);
    Frame frame{graphics, 4000, 2000};
    auto api = renderer(frame);
    graphics.TranslateTransform(0, -400);
    const ui::Drawing d{api, 0, 0, 3};
    for (int i = 0; i < count; ++i)
        ui::row_icon(d, static_cast<Icon>(i), (48 + 72.f * i) / 3, 448 / 3.f, ui::white);
    check(image.Save(L"icons.png", &png) == Ok, "Icon sheet save failed");
}

void test_banner()
{
    const auto path = std::filesystem::temp_directory_path() /
        ("Veyron-banner-" + std::to_string(GetCurrentProcessId()) + ".png");
    {
        Bitmap bands(160, 90);
        Graphics g(&bands);
        g.Clear(Color(0, 0, 255));
        SolidBrush red(Color(255, 0, 0));
        g.FillRectangle(&red, 0, 20, 160, 40);
        check(bands.Save(path.c_str(), &png) == Ok, "Cannot write banner fixture");
    }
    Overlay overlay(path);
    check(std::filesystem::remove(path), "Banner file still locked");
    Bitmap bitmap(500, 500);
    Graphics graphics(&bitmap);
    Frame frame{graphics, 1920, 1080};
    auto api = renderer(frame);
    frame.reject_upload = true;
    overlay.draw(api, {}, 1);
    overlay.draw(api, {}, 2);
    check(frame.canvases.empty() && frame.uploads == 1 && !frame.draws && frame.fallback_labels,
          "Upload fallback failed");
    overlay.hide(api);
    frame.reject_upload = false;
    frame.fallback_labels = 0;
    overlay.draw(api, {}, 3);
    check(frame.draws == 1 && !frame.fallback_labels, "Reopen did not retry canvases");
    const auto& photo = frame.canvases.at(frame.banner);
    for (unsigned y : {5u, photo.height - 6}) {
        const auto i = (y * photo.width + photo.width * 3 / 4) * 4;
        check(photo.pixels[i + 2] > 245 && photo.pixels[i] < 10, "Wrong banner crop or colors");
    }
    overlay.hide(api);
    Overlay missing(path);
    missing.draw(api, {}, 4);
    const auto& builtin = frame.canvases.at(frame.banner);
    const auto sky = (5 * builtin.width + builtin.width * 3 / 4) * 4;
    const auto horizon = ((builtin.height - 6) * builtin.width + builtin.width * 3 / 4) * 4;
    check(frame.draws == 2 && builtin.pixels[sky + 3] == 255 && builtin.pixels[sky] > builtin.pixels[sky + 2] &&
          builtin.pixels[horizon + 2] > builtin.pixels[horizon],
          "Missing banner should use the built-in harbor header");
    missing.hide(api);
    check(frame.canvases.empty(), "Fallback canvases were not released");
}

}

int wmain(int argc, wchar_t** argv)
{
    GdiplusStartupInput input;
    ULONG_PTR token{};
    check(GdiplusStartup(&token, &input, nullptr) == Ok, "GDI+ failed to start");
    test_banner();
    icon_sheet();
    if (argc > 1)
        banner_path = argv[1];
    Menu menu;
    preview(1920, 1080, menu, L"home.png", true);
    menu.handle(Action::select);
    preview(1920, 1080, menu, L"player.png", false);
    menu.result = ToolResult::checking;
    menu.progress = 60;
    preview(1920, 1080, menu, L"checking.png", false);
    menu.result = ToolResult::none;
    menu.handle(Action::down);
    menu.handle(Action::select);
    preview(1920, 1080, menu, L"toggles.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::down);
    menu.result = ToolResult::no_vehicle;
    preview(1280, 720, menu, L"on-foot.png", true);
    menu.prompts = Prompts::playstation;
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::down);
    menu.handle(Action::right);
    menu.handle(Action::right);
    preview(1920, 1080, menu, L"teleport.png", true);
    menu.result = ToolResult::checking;
    menu.progress = 40;
    preview(1920, 1080, menu, L"teleporting.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.hour = 19;
    preview(2560, 1440, menu, L"time.png", false);
    menu.result = ToolResult::time_set;
    preview(1920, 1080, menu, L"applied.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    preview(1920, 1080, menu, L"settings.png", false);
    menu.preferences = {125, 60};
    menu.handle(Action::up);
    menu.prompts = Prompts::keyboard;
    preview(2560, 1440, menu, L"reset.png", true);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::up);
    menu.prompts = Prompts::xbox;
    preview(1280, 720, menu, L"controls.png", false);
    menu.prompts = Prompts::nintendo;
    menu.preferences = {80, 100};
    preview(3440, 1440, menu, L"ultrawide.png", true);

    Menu garage;
    garage.preferences.favorites.add(catalog::find_model("banshee"));
    garage.preferences.recent.push_front(catalog::find_model("akane"));
    garage.handle(Action::down);
    garage.handle(Action::select);
    garage.handle(Action::select);
    preview(1920, 1080, garage, L"spawn.png", false);
    for (int i = 0; i < 3; ++i)
        garage.handle(Action::down);
    garage.handle(Action::select);
    garage.handle(Action::down);
    preview(1920, 1080, garage, L"classes.png", true);
    garage.handle(Action::select);
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::pin);
    garage.prompts = Prompts::playstation;
    preview(1920, 1080, garage, L"cars.png", false);
    garage.result = ToolResult::spawning;
    garage.progress = 55;
    preview(1920, 1080, garage, L"spawning.png", true);
    garage.result = ToolResult::spawned;
    garage.spawned = garage.selected().vehicle;
    garage.prompts = Prompts::keyboard;
    preview(1920, 1080, garage, L"spawned.png", false);
    garage.result = ToolResult::none;
    garage.handle(Action::back);
    garage.handle(Action::back);
    garage.handle(Action::up);
    garage.handle(Action::up);
    garage.handle(Action::up);
    garage.handle(Action::select);
    preview(1920, 1080, garage, L"search-empty.png", false);
    for (const char letter : std::string_view("gro"))
        garage.type(letter);
    preview(1920, 1080, garage, L"search.png", true);
    garage.type('\b');
    garage.type('\b');
    garage.type('\b');
    garage.type('\b');
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::select);
    preview(1920, 1080, garage, L"recent.png", false);
    garage.handle(Action::back);
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::select);
    garage.handle(Action::down);
    garage.handle(Action::select);
    garage.prompts = Prompts::xbox;
    preview(1280, 720, garage, L"options.png", true);
    GdiplusShutdown(token);
}
