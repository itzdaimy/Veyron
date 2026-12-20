#pragma once

#include "drawing.hpp"
#include "menu/menu.hpp"

namespace veyron::ui {

void row_icon(const Drawing& draw, Page page, int row, float x, float y, Color color) noexcept;
void chevron(const Drawing& draw, float x, float y, int side, Color color) noexcept;
void face_button(const Drawing& draw, Prompts prompts, bool select, float x, float y) noexcept;
void keycap(const Drawing& draw, std::string_view key, float x, float y, float w) noexcept;

}
