#include "menu/overlay.hpp"
#include "menu/render/symbols.hpp"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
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

struct Frame {
    Graphics& graphics;
    float width, height;
    int clips = 0;
    int labels = 0;
    int primitives = 0;
    std::vector<BYTE> pixels;
    unsigned canvas_width = 0, canvas_height = 0;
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
        check(!f.canvas_width && w && w <= 1024 && h <= 1024 && w * 88 == h * 384, "Invalid banner canvas");
        f.canvas_width = w;
        f.canvas_height = h;
        return 1u;
    };
    api.update_canvas = [](void* ctx, unsigned id, const BYTE* data, size_t length, unsigned stride) {
        auto& f = *static_cast<Frame*>(ctx);
        check(id == 1 && stride == f.canvas_width * 4 && length == stride * f.canvas_height, "Invalid RGBA upload");
        ++f.uploads;
        if (f.reject_upload)
            return 0;
        f.pixels.assign(data, data + length);
        for (size_t i = 0; i < length; i += 4)
            std::swap(f.pixels[i], f.pixels[i + 2]);
        return 1;
    };
    api.draw_canvas = [](void* ctx, unsigned id, float x, float y, float w, float h, float, float, float, float) {
        auto& f = *static_cast<Frame*>(ctx);
        f.bounds(x, y, w, h);
        check(id == 1 && !f.pixels.empty(), "Missing canvas upload");
        Bitmap bitmap(f.canvas_width, f.canvas_height, f.canvas_width * 4, PixelFormat32bppARGB, f.pixels.data());
        check(f.graphics.DrawImage(&bitmap, x, y, w, h) == Ok, "Banner drawing failed");
        ++f.draws;
        return 1;
    };
    api.destroy_canvas = [](void* ctx, unsigned id) {
        auto& f = *static_cast<Frame*>(ctx);
        check(id == 1 && f.canvas_width, "Double canvas release");
        f.canvas_width = 0;
        f.pixels.clear();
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
    graphics.TranslateTransform(24 - width * 0.025f, 24 - height * 0.13f);
    Overlay overlay(banner_path);
    overlay.draw(api, menu, 10);
    check(frame.clips == 0 && frame.labels >= 4, "Invalid opening frame");
    graphics.ResetTransform();
    graphics.FillRectangle(&scene, 0, 0, w, h);
    graphics.TranslateTransform(24 - width * 0.025f, 24 - height * 0.13f);
    frame.labels = 0;
    frame.primitives = 0;
    overlay.draw(api, menu, 200);
    std::printf("%ls: %d HUD draw calls\n", name, frame.primitives);
    check(frame.clips == 0 && frame.labels >= 4, "Invalid settled frame");

    if (!banner_path.empty())
        check(frame.uploads == 1 && frame.draws == 2, "Banner should be uploaded once per opening");
    overlay.hide(api);
    check(!frame.canvas_width, "Banner canvas was not released");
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
    check(!frame.canvas_width && frame.uploads == 1 && !frame.draws && frame.labels, "Upload fallback failed");
    overlay.hide(api);
    frame.reject_upload = false;
    overlay.draw(api, {}, 3);
    check(frame.draws == 1, "Reopen did not retry banner");
    for (unsigned y : {5u, frame.canvas_height - 6}) {
        const auto i = (y * frame.canvas_width + frame.canvas_width * 3 / 4) * 4;
        check(frame.pixels[i + 2] > 245 && frame.pixels[i] < 10, "Wrong banner crop or colors");
    }
    overlay.hide(api);
    Overlay missing(path);
    missing.draw(api, {}, 4);
    check(!frame.canvas_width && frame.draws == 1, "Missing banner fallback failed");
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
    GdiplusShutdown(token);
}
