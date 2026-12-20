#pragma once

#include "menu.hpp"
#include "render/banner.hpp"
#include "render/text/typesetter.hpp"

#include <vise.h>

namespace veyron {

bool drawable(const vise_draw_api_v1* draw) noexcept;

class Overlay {
public:
    Overlay() = default;
    explicit Overlay(const std::filesystem::path& path) noexcept : banner(path) {}

    void draw(const vise_draw_api_v1& api, Menu menu, std::uint64_t now) noexcept;
    void hide(const vise_draw_api_v1& api) noexcept;

private:
    ui::Banner banner;
    ui::Typesetter type;
    Menu previous{};
    bool visible = false;
    std::uint64_t entered = 0;
    std::uint64_t moved = 0;
    float scroll_offset = 0;
};

}
