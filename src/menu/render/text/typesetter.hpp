#pragma once

#include "menu/render/color.hpp"

#include <vise.h>

#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

namespace veyron::ui {

enum class Face : std::uint8_t { display, label, strong, body };

class Rasterizer;

class Typesetter {
public:
    Typesetter() noexcept;
    Typesetter(Typesetter&&) noexcept;
    Typesetter& operator=(Typesetter&&) noexcept;
    ~Typesetter();

    bool draw(const vise_draw_api_v1& api, std::string_view text, Face face, int size, float x, float middle,
              int align, Color color) noexcept;
    void release(const vise_draw_api_v1& api) noexcept;

private:
    struct Label;
    Label* find(std::string_view text, Face face, int size) noexcept;
    Label* add(const vise_draw_api_v1& api, std::string_view text, Face face, int size) noexcept;
    bool upload(const vise_draw_api_v1& api, Label& label) noexcept;

    std::unique_ptr<Rasterizer> rasterizer;
    std::vector<Label> labels;
    std::uint64_t clock = 0;
    bool unavailable = false;
    bool rejected = false;
};

}
