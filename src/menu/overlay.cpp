#include "overlay.hpp"
#include "render/symbols.hpp"

#include <algorithm>
#include <cstdio>

namespace veyron {

using namespace ui;

bool drawable(const vise_draw_api_v1* draw) noexcept
{
    return draw && draw->size >= sizeof(*draw) && draw->draw_rect && draw->draw_line && draw->draw_text_px &&
           std::isfinite(draw->viewport_width) && draw->viewport_width > 0 &&
           std::isfinite(draw->viewport_height) && draw->viewport_height > 0;
}

static void binding(const Drawing& d, int row, Prompts device, float y, Color color) noexcept
{
    constexpr std::string_view keyboard[] = {"F3", "Up / Down", "Left / Right", "Enter", "Backspace", "F3 / Backspace"};
    constexpr std::string_view gamepad[] = {"F3", "D-pad", "D-pad Left / Right"};
    if (device != Prompts::keyboard && row >= 3)
        face_button(d, device, row == 3, 340, y);
    else
        d.text(device == Prompts::keyboard ? keyboard[row] : gamepad[row], 351, y, 18, color, VISE_TEXT_ALIGN_RIGHT);
}

static void row_content(const Drawing& d, const Menu& menu, int row, float y, float pulse) noexcept
{
    constexpr std::string_view controls[] = {"Open menu", "Navigate", "Adjust value", "Select", "Go back", "Close menu"};
    const bool selected = row == menu.row;
    const auto color = selected ? ink : white;
    const float inset = selected ? 5.f * (1 - pulse) : 0;
    if (selected) {
        d.gradient(14, y - 23, 356, 46, white, {0.72f, 0.66f, 0.77f, 0.88f});
        d.rect(14, y - 23, 356, 1, white.alpha(0.55f));
        d.rect(14, y + 22, 356, 1, white.alpha(0.4f));
    }

    if (menu.page == Page::controls) {
        d.text(controls[row], 28 + inset, y, 21, color);
        binding(d, row, menu.prompts, y, color);
        return;
    }
    const auto& item = menu.entries()[row];
    row_icon(d, item.icon, 37 + inset, y, color);
    d.text(item.label, 61 + inset, y, 22, color);
    if (item.destination != Page::home)
        chevron(d, 344, y, 1, color);
    if (item.tool != Tool::set_time && item.icon != Icon::scale && item.icon != Icon::opacity)
        return;
    char label[8];
    if (item.tool == Tool::set_time)
        std::snprintf(label, sizeof(label), "%02d:00", menu.hour);
    else
        std::snprintf(label, sizeof(label), "%d%%", row == 0 ? menu.preferences.scale : menu.preferences.opacity);
    d.text(label, 305, y, 20, color, VISE_TEXT_ALIGN_CENTER);
    if (selected) {
        chevron(d, 261, y, -1, color);
        chevron(d, 349, y, 1, color);
    }
}

static std::string_view select_label(const Menu& menu) noexcept
{
    if (menu.page == Page::settings)
        return menu.row == 2 ? "RESTORE" : "ADJUST";
    if (menu.selected_tool() != Tool::none)
        return menu.selected_tool() == Tool::set_time ? "SET TIME" : "APPLY";
    return "SELECT";
}

static void footer(const Drawing& d, const Menu& menu, float y) noexcept
{
    d.gradient(15, y - 24, 354, 1, pink.alpha(0.82f), pink.alpha(0.1f));
    const bool keys = menu.prompts == Prompts::keyboard;
    const bool home = menu.page == Page::home;
    const bool checking = menu.result == ToolResult::checking;
    if (menu.page != Page::controls && !checking) {
        const float button = keys ? 187.f : 252.f;
        d.text(select_label(menu), button - (keys ? 35 : 19), y, 16, white, VISE_TEXT_ALIGN_RIGHT, VISE_TEXT_WEIGHT_BOLD);
        if (keys)
            keycap(d, "Enter", button, y, 50);
        else
            face_button(d, menu.prompts, true, button, y);
    }
    d.text(home ? "CLOSE" : checking ? "CANCEL" : "BACK", keys ? 266.f : 335.f, y, 16, white,
           VISE_TEXT_ALIGN_RIGHT, VISE_TEXT_WEIGHT_BOLD);
    if (keys)
        keycap(d, "Backspace", 320, y, 90);
    else
        face_button(d, menu.prompts, false, 354, y);
}

static float ease_out(std::uint64_t elapsed, float duration) noexcept
{
    const float remaining = std::max(0.f, 1.f - static_cast<float>(elapsed) / duration);
    return remaining * remaining * remaining;
}

void Overlay::hide(const vise_draw_api_v1& api) noexcept
{
    if (!visible)
        return;
    banner.release(api);
    visible = false;
}

void Overlay::draw(const vise_draw_api_v1& api, Menu menu, std::uint64_t now) noexcept
{
    const bool changed = !visible || previous.page != menu.page;
    if (changed)
        entered = now;
    if (changed || previous.row != menu.row) {
        moved = now;
        scroll_offset = changed ? 0.f : std::clamp((menu.first_row - previous.first_row) * 7.f, -7.f, 7.f);
    }
    previous = menu;
    visible = true;

    const float slide = ease_out(now - entered, 140);
    const float pulse = ease_out(now - moved, 110);
    const float scale = std::min(api.viewport_width / 1600.f, api.viewport_height / 1080.f)
                        * menu.preferences.scale / 100.f;
    Drawing d{api, api.viewport_width * 0.025f - 9 * slide * scale, api.viewport_height * 0.13f, scale};
    const float bottom = list_top + row_height * menu.visible_rows();
    const float footer_top = bottom + (menu.selected_tool() != Tool::none ? tool_note_height : 0);
    const float height = footer_top + 56;
    const float alpha = menu.preferences.opacity / 100.f;
    d.rect(3, 4, width + 1, height, {0.03f, 0.02f, 0.06f, 0.16f});
    d.gradient(0, header_height, width, height - header_height,
               {0.10f, 0.10f, 0.155f, alpha}, {0.22f, 0.14f, 0.25f, alpha});
    banner.draw(d);
    constexpr std::string_view headings[] = {"HOME", "PLAYER", "VEHICLE", "WORLD", "SETTINGS", "CONTROLS"};
    heading(d, headings[static_cast<unsigned>(menu.page)]);
    char position[16];
    std::snprintf(position, sizeof(position), "%d  /  %d", menu.row + 1, menu.rows());
    d.text(menu.save_failed ? "Save failed" : position, 364, 111, 17, menu.save_failed ? pink : muted,
           VISE_TEXT_ALIGN_RIGHT);

    const bool clip = api.push_clip_rect && api.pop_clip_rect;
    if (clip)
        api.push_clip_rect(api.ctx, d.x, d.y + list_top * scale, width * scale, (bottom - list_top) * scale);
    for (int i = 0; i < menu.visible_rows(); ++i) {
        const float y = list_top + row_height * i + (clip ? pulse * scroll_offset : 0);
        if (i)
            d.gradient(16, y, 350, 1, white.alpha(0.22f), white.alpha(0.03f));
        row_content(d, menu, menu.first_row + i, y + row_height / 2, pulse);
    }
    if (clip)
        api.pop_clip_rect(api.ctx);
    if (menu.visible_rows() < menu.rows()) {
        const float unit = (bottom - list_top) / menu.rows();
        d.rect(375, list_top, 3, bottom - list_top, white.alpha(0.17f), 1.5f);
        d.rect(375, list_top + menu.first_row * unit, 3, unit * menu.visible_rows(), pink, 1.5f);
    }
    if (menu.selected_tool() != Tool::none)
        tool_note(d, menu, bottom + tool_note_height / 2 + 3);
    footer(d, menu, footer_top + 30);
}

}
