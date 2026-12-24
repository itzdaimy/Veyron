#pragma once

#include "menu/overlay.hpp"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace screens {

using namespace Gdiplus;
using namespace veyron;

inline constexpr CLSID png{0x557cf406, 0x1a04, 0x11d3, {0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
extern std::filesystem::path banner_path;
extern bool real_photos;

void check(bool valid, const char* message);

inline constexpr std::size_t live_canvas_limit = 16;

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
    unsigned photo = 0;
    int created = 0;
    int uploads = 0, draws = 0;
    int photo_draws = 0;
    bool reject_upload = false;
    float right = 0.34f;
    std::optional<RectF> area;
    std::size_t peak = 0;
    std::size_t others = 0;
    std::vector<RectF> clip_stack;
    std::vector<std::pair<std::optional<RectF>, std::function<void()>>> commands;

    void bounds(float x, float y, float w = 0, float h = 0)
    {
        ++primitives;
        if (area) {
            check(area->Contains(RectF(x, y, w, h)), "Drawing outside its corner of the screen");
            return;
        }
        check(x >= 0 && y > height * 0.11f && x + w < width * right && y + h < height * 0.63f,
              "Drawing outside panel safe area");
    }

    void record(std::function<void()> paint)
    {
        commands.emplace_back(clip_stack.empty() ? std::nullopt : std::optional<RectF>(clip_stack.back()),
                              std::move(paint));
    }

    void present(bool paint_frame = true)
    {
        check(clip_stack.empty(), "Clip rects left open at the end of the frame");
        for (auto& [clip, paint] : commands) {
            if (!paint_frame)
                break;
            if (clip)
                graphics.SetClip(*clip);
            else
                graphics.ResetClip();
            paint();
        }
        graphics.ResetClip();
        commands.clear();
    }
};

vise_draw_api_v1 renderer(Frame& frame);
void render(Overlay& overlay, const vise_draw_api_v1& api, Frame& frame, const Menu& menu, std::uint64_t now);
preview::Source photo_source();
bool shows_card(const Menu& menu);
bool shows_colors(const Menu& menu);
struct Screen {
    std::unique_ptr<Bitmap> image;
    int draw_calls = 0;
};

Screen draw_screen(float width, float height, const Menu& menu, bool bright, bool photos);
void snapshot(float width, float height, const Menu& menu, const wchar_t* name, bool bright);

}
