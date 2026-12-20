#include "typesetter.hpp"
#include "rasterizer.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace veyron::ui {

namespace {

constexpr std::size_t label_limit = 96;
constexpr int largest_size = 160;

bool has_canvases(const vise_draw_api_v1& api) noexcept
{
    return api.create_canvas && api.update_canvas && api.draw_canvas && api.destroy_canvas;
}

}

struct Typesetter::Label {
    std::string text;
    Face face;
    int size;
    Glyphs glyphs;
    std::uint32_t canvas = 0;
    std::uint64_t used = 0;
};

Typesetter::Typesetter() noexcept = default;
Typesetter::Typesetter(Typesetter&&) noexcept = default;
Typesetter& Typesetter::operator=(Typesetter&&) noexcept = default;
Typesetter::~Typesetter() = default;

bool Typesetter::draw(const vise_draw_api_v1& api, std::string_view text, Face face, int size, float x,
                      float middle, int align, Color color) noexcept
{
    if (text.empty())
        return true;
    if (unavailable || rejected || size <= 0 || size > largest_size || text.size() > 255 || !has_canvases(api))
        return false;

    Label* label = find(text, face, size);
    if (!label)
        label = add(api, text, face, size);
    if (!label || !upload(api, *label))
        return false;
    label->used = ++clock;

    const auto& glyphs = label->glyphs;
    const float start = align == VISE_TEXT_ALIGN_CENTER  ? x - glyphs.advance / 2
                        : align == VISE_TEXT_ALIGN_RIGHT ? x - glyphs.advance
                                                         : x;
    return api.draw_canvas(api.ctx, label->canvas, std::round(start) - glyphs.left, std::round(middle - glyphs.middle),
                           static_cast<float>(glyphs.width), static_cast<float>(glyphs.height), color.r, color.g,
                           color.b, color.a) != 0;
}

void Typesetter::release(const vise_draw_api_v1& api) noexcept
{
    for (auto& label : labels) {
        if (label.canvas && api.destroy_canvas)
            api.destroy_canvas(api.ctx, label.canvas);
        label.canvas = 0;
    }
    rejected = false;
}

Typesetter::Label* Typesetter::find(std::string_view text, Face face, int size) noexcept
{
    for (auto& label : labels)
        if (label.size == size && label.face == face && label.text == text)
            return &label;
    return nullptr;
}

Typesetter::Label* Typesetter::add(const vise_draw_api_v1& api, std::string_view text, Face face, int size) noexcept
{
    if (!rasterizer) {
        rasterizer = Rasterizer::create();
        unavailable = !rasterizer;
        if (unavailable)
            return nullptr;
    }

    try {
        Label label{std::string(text), face, size};
        if (!rasterizer->render(text, face, size, label.glyphs))
            return nullptr;
        if (labels.size() >= label_limit) {
            const auto oldest = std::min_element(labels.begin(), labels.end(),
                                                 [](const Label& a, const Label& b) { return a.used < b.used; });
            if (oldest->canvas)
                api.destroy_canvas(api.ctx, oldest->canvas);
            labels.erase(oldest);
        }
        labels.push_back(std::move(label));
    } catch (...) {
        return nullptr;
    }
    return &labels.back();
}

bool Typesetter::upload(const vise_draw_api_v1& api, Label& label) noexcept
{
    if (label.canvas)
        return true;
    const auto& glyphs = label.glyphs;
    label.canvas = api.create_canvas(api.ctx, glyphs.width, glyphs.height);
    if (label.canvas &&
        api.update_canvas(api.ctx, label.canvas, glyphs.pixels.data(), glyphs.pixels.size(), glyphs.width * 4))
        return true;
    if (label.canvas)
        api.destroy_canvas(api.ctx, label.canvas);
    label.canvas = 0;
    rejected = true;
    return false;
}

}
