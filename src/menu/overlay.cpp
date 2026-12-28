#include "overlay.hpp"
#include "pages/pages.hpp"
#include "render/card.hpp"
#include "render/symbols.hpp"
#include "preview/store/pictures.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>

namespace veyron {

using namespace ui;

bool drawable(const vise_draw_api_v1* draw) noexcept
{
    constexpr auto needed = offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(draw->destroy_canvas);
    return draw && draw->size >= needed && draw->draw_rect && draw->draw_line && draw->draw_text_px &&
           std::isfinite(draw->viewport_width) && draw->viewport_width > 0 &&
           std::isfinite(draw->viewport_height) && draw->viewport_height > 0;
}

namespace {

struct Caption {
    std::array<char, 96> text{};
    std::size_t length = 0;

    void add(std::string_view part) noexcept
    {
        for (const char c : part) {
            if (length + 1 >= text.size())
                return;
            text[length++] = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
        }
    }

    std::string_view view() const noexcept { return {text.data(), length}; }
};

struct RowLabel {
    std::array<char, 80> text{};
    std::size_t length = 0;

    explicit RowLabel(const Row& row) noexcept
    {
        length = row.label.copy(text.data(), text.size() - 8);
        if (row.number)
            length += static_cast<std::size_t>(std::snprintf(text.data() + length, text.size() - length, " %d", row.number));
    }

    std::string_view view() const noexcept { return {text.data(), length}; }
};

Caption breadcrumb(const Menu& menu) noexcept
{
    Caption trail;
    const int depth = menu.navigator.levels_open();
    int first = 1;
    const auto length_from = [&](int from) {
        std::size_t total = 0;
        for (int i = from; i < depth - 1; ++i)
            total += pages::view(menu, menu.navigator.level(i).page).title.size() + 3;
        return total;
    };
    while (first < depth - 1 && length_from(first) > 46)
        ++first;
    if (first > 1)
        trail.add("\xE2\x80\xA6 \xE2\x80\xBA ");
    for (int i = first; i < depth - 1; ++i) {
        if (i > first)
            trail.add(" \xE2\x80\xBA ");
        trail.add(pages::view(menu, menu.navigator.level(i).page).title);
    }
    return trail;
}

void binding(const Drawing& d, int row, const Menu& menu, float y, Color color) noexcept
{
    const auto device = menu.prompts;
    const auto open = menu_key_name(menu.preferences.menu_key);
    std::array<char, 32> close{};
    std::snprintf(close.data(), close.size(), "%.*s / Backspace", static_cast<int>(open.size()), open.data());
    const std::string_view keyboard[] = {open, "Up / Down", "Left / Right", "Enter", "Backspace", close.data(), "F"};
    const std::string_view gamepad[] = {open, "D-pad", "D-pad Left / Right"};
    if (device != Prompts::keyboard && row >= 3)
        face_button(d, device, row == 3 ? Button::select : row == 6 ? Button::pin : Button::back, 340, y);
    else
        d.text(device == Prompts::keyboard ? keyboard[row] : gamepad[row], 351, y, 17, color, VISE_TEXT_ALIGN_RIGHT);
}

float fitting(const Drawing& d, std::string_view text, float size, Face face, float room) noexcept
{
    const float needed = d.measure(text, size, face);
    return needed > room ? size * room / needed : size;
}

void row_content(const Drawing& d, const Menu& menu, const Row& row, bool selected, float y, float pulse) noexcept
{
    const auto color = selected ? ink : white;
    const auto face = selected ? Face::strong : Face::label;
    const float inset = selected ? 5.f * (1 - pulse) : 0;
    if (selected)
        d.gradient(14, y - 23, 356, 46, {0.988f, 0.984f, 1.f}, {0.85f, 0.79f, 0.9f, 0.92f});

    if (row.kind == RowKind::binding) {
        d.text(row.label, 28 + inset, y, 20, color, VISE_TEXT_ALIGN_LEFT, face);
        binding(d, row.binding, menu, y, color);
        return;
    }
    if (row.kind == RowKind::field) {
        if (!selected)
            d.frame(16, y - 21, 352, 42, pink.alpha(0.75f));
        const bool empty = menu.query().empty();
        row_icon(d, row.icon, 37 + inset, y, selected ? ink : pink);
        d.text(row.label, 61 + inset, y, 19, empty ? (selected ? ink.alpha(0.55f) : muted) : color,
               VISE_TEXT_ALIGN_LEFT, empty ? Face::body : face);
        d.text(row.shown_value(), 351, y, 14, selected ? ink.alpha(0.7f) : muted, VISE_TEXT_ALIGN_RIGHT, Face::body);
        return;
    }

    const auto label_color = row.kind == RowKind::info ? (selected ? ink.alpha(0.6f) : muted) : color;
    const RowLabel full_label(row);
    const auto label = full_label.view();
    const bool long_label = label.size() > 22;
    row_icon(d, row.icon, 37 + inset, y, label_color);
    const bool has_distance = row.kind == RowKind::action && !row.shown_value().empty();
    const float label_room = row.kind == RowKind::link || has_distance ? 210.f : 290.f;
    const float label_size = fitting(d, label, long_label ? 17.f : 20.f, face, label_room);
    d.text(label, 61 + inset, y, label_size, label_color, VISE_TEXT_ALIGN_LEFT, face);
    const auto detail = [&](float right) {
        const float room = right - 76 - d.measure(label, label_size, face);
        if (!row.detail.empty() && d.measure(row.detail, 14, Face::body) <= room)
            d.text(row.detail, right, y, 14, selected ? ink.alpha(0.7f) : muted, VISE_TEXT_ALIGN_RIGHT, Face::body);
    };

    switch (row.kind) {
    case RowKind::link:
        chevron(d, 344, y, 1, color);
        if (!row.shown_value().empty())
            d.text(row.shown_value(), 326, y, 16, selected ? ink.alpha(0.7f) : muted, VISE_TEXT_ALIGN_RIGHT,
                   Face::body);
        else
            detail(326);
        return;
    case RowKind::toggle:
        switch_mark(d, 334, y, row.on, selected);
        detail(306);
        return;
    case RowKind::choice: {
        const float size = row.shown_value().size() > 8 ? 15.5f : 19.f;
        const float room = std::max(44.f, d.measure(row.shown_value(), size, face) / 2 + 13);
        d.text(row.shown_value(), 349 - room, y, size, color, VISE_TEXT_ALIGN_CENTER, face);
        if (selected) {
            chevron(d, 349 - 2 * room, y, -1, color);
            chevron(d, 349, y, 1, color);
        }
        return;
    }
    case RowKind::info:
        if (!row.shown_value().empty())
            d.text(row.shown_value(), 351, y, 15, selected ? ink.alpha(0.7f) : muted, VISE_TEXT_ALIGN_RIGHT,
                   Face::body);
        return;
    case RowKind::car:
    case RowKind::action:
        if (has_distance) {
            d.text(row.shown_value(), 351, y, 16, selected ? ink.alpha(0.7f) : muted, VISE_TEXT_ALIGN_RIGHT, Face::body);
            return;
        }
        if (row.pinned)
            pin_mark(d, 344, y);
        detail(row.pinned ? 326.f : 351.f);
        return;
    default:
        return;
    }
}

std::string_view select_label(const Row& row) noexcept
{
    switch (row.kind) {
    case RowKind::link: return "OPEN";
    case RowKind::car: return "SPAWN";
    case RowKind::toggle: return row.on ? "TURN OFF" : "TURN ON";
    case RowKind::field:
        return row.profile == ProfileAction::save_new || row.tool == Tool::set_plate ||
                       row.garage == GarageAction::rename || row.outfit == OutfitAction::rename ||
                       row.location == LocationAction::rename ? "SAVE" : std::string_view{};
    case RowKind::info:
    case RowKind::binding: return {};
    default: break;
    }
    switch (row.update) {
    case UpdateChoice::install: return "UPDATE";
    case UpdateChoice::copy_link: return "COPY";
    case UpdateChoice::later:
    case UpdateChoice::skip: return "SELECT";
    default: break;
    }
    switch (row.profile) {
    case ProfileAction::load: return "LOAD";
    case ProfileAction::overwrite: return "SAVE";
    case ProfileAction::add_copied: return "ADD";
    case ProfileAction::open_folder:
    case ProfileAction::show_file: return "OPEN";
    case ProfileAction::copy_text: return "COPY";
    case ProfileAction::remove: return "DELETE";
    default: break;
    }
    switch (row.garage) {
    case GarageAction::park:
    case GarageAction::replace: return "SAVE";
    case GarageAction::spawn: return "SPAWN";
    case GarageAction::put_on: return "PUT ON";
    case GarageAction::remove: return "DELETE";
    default: break;
    }
    switch (row.outfit) {
    case OutfitAction::save:
    case OutfitAction::replace: return "SAVE";
    case OutfitAction::wear: return "WEAR";
    case OutfitAction::undo: return "UNDO";
    case OutfitAction::remove: return "DELETE";
    default: break;
    }
    switch (row.location) {
    case LocationAction::save: return "SAVE";
    case LocationAction::move_here: return "MOVE";
    case LocationAction::remove: return "DELETE";
    default: break;
    }
    switch (row.setting) {
    case Setting::reset: return "RESTORE";
    case Setting::scale:
    case Setting::opacity:
    case Setting::run_speed:
    case Setting::damage:
    case Setting::special_ammo:
    case Setting::wind:
    case Setting::slow_motion:
    case Setting::traffic:
    case Setting::people:
    case Setting::engine_power:
    case Setting::top_speed:
    case Setting::drive_style:
    case Setting::drive_speed:
    case Setting::loadout:
    case Setting::account:
    case Setting::speed_unit:
    case Setting::dash_spot:
    case Setting::mix_layer:
    case Setting::camera_speed:
    case Setting::camera_fov:
    case Setting::noclip_speed:
    case Setting::guard_weapon:
    case Setting::amount: return "ADJUST";
    default: break;
    }
    switch (row.tool) {
    case Tool::none: return "SELECT";
    case Tool::set_time: return "SET TIME";
    case Tool::waypoint:
    case Tool::to_my_car:
    case Tool::place:
    case Tool::saved_location:
    case Tool::to_camera:
    case Tool::location: return "TELEPORT";
    case Tool::bring_guards:
    case Tool::bring_car: return "BRING";
    case Tool::hire_guard: return "HIRE";
    case Tool::dismiss_guards: return "SEND AWAY";
    case Tool::everything_off: return "TURN OFF";
    case Tool::undo_teleport: return "UNDO";
    case Tool::heal_guards:
    case Tool::heal: return "HEAL";
    case Tool::clean_record: return "CLEAN";
    case Tool::reveal_map: return "REVEAL";
    case Tool::set_wanted:
    case Tool::set_temper:
    case Tool::set_weather: return "SET";
    case Tool::set_dirt:
    case Tool::set_paint:
    case Tool::set_stance: return "ADJUST";
    case Tool::fit_part: return "FIT";
    case Tool::full_upgrade: return "UPGRADE";
    case Tool::back_to_stock:
    case Tool::original_paint: return "RESTORE";
    case Tool::random_plate: return "CHANGE";
    case Tool::play_animation: return "PLAY";
    case Tool::stop_animation: return "STOP";
    case Tool::refill_ammo:
    case Tool::fill_all_ammo:
    case Tool::armor: return "REFILL";
    case Tool::give_weapon:
    case Tool::get_loadout: return "GET";
    case Tool::save_loadout: return "SAVE";
    case Tool::free_camera:
    case Tool::noclip:
    case Tool::drive: return "SELECT";
    case Tool::add_money: return "ADD";
    case Tool::remove_money: return "REMOVE";
    default: return "APPLY";
    }
}

void prompt(const Drawing& d, std::string_view label, Prompts device, Button button, std::string_view key,
            float key_width, float x, float y) noexcept
{
    const bool keys = device == Prompts::keyboard;
    d.text(label, x - (keys ? key_width / 2 + 10 : 19), y, 16, white, VISE_TEXT_ALIGN_RIGHT, Face::display);
    if (keys)
        keycap(d, key, x, y, key_width);
    else
        face_button(d, device, button, x, y);
}

void footer(const Drawing& d, const Menu& menu, const Row& row, float y) noexcept
{
    d.gradient(15, y - 24, 354, 1, pink.alpha(0.82f), pink.alpha(0.1f));
    const auto device = menu.prompts;
    const bool keys = device == Prompts::keyboard;
    const bool home = menu.page().kind == PageKind::home;
    const bool checking = menu.result == ToolResult::checking || menu.downloading();
    const bool pinning = row.kind == RowKind::car && !menu.typing();
    const bool erasing = menu.typing() && keys && !menu.query().empty();
    const auto back = home ? "CLOSE" : checking ? "CANCEL" : erasing ? "ERASE" : "BACK";
    prompt(d, back, device, Button::back, "Backspace", 90, keys ? 320.f : 354.f, y);

    const auto action = checking ? std::string_view{} : select_label(row);
    if (action.empty())
        return;
    if (pinning) {
        prompt(d, "PIN", device, Button::pin, "F", 26, keys ? 205.f : 266.f, y);
        prompt(d, action, device, Button::select, "Enter", 50, keys ? 125.f : 194.f, y);
    } else {
        prompt(d, action, device, Button::select, "Enter", 50, keys ? 187.f : 252.f, y);
    }
}

float ease_out(std::uint64_t elapsed, float duration) noexcept
{
    const float remaining = std::max(0.f, 1.f - static_cast<float>(elapsed) / duration);
    return remaining * remaining * remaining;
}

}

Overlay::Overlay(const std::filesystem::path& path, preview::Source source)
    : banner(path), photos(std::make_unique<preview::Cache>(std::move(source)))
{
}

void Overlay::hide(const vise_draw_api_v1& api) noexcept
{
    if (!visible)
        return;
    banner.release(api);
    type.release(api);
    photo.release(api);
    visible = false;
}

bool Overlay::photo_report(preview::Report& report) noexcept
{
    return photos && photos->take_report(report);
}

void Overlay::draw_card(const vise_draw_api_v1& api, const Menu& menu, const Drawing& panel,
                        std::uint64_t now) noexcept
{
    const auto* car = catalog::vehicle(menu.selected().vehicle);
    const std::uint64_t key = car && menu.preferences.photos ? preview::car_picture(car->hash) : 0;
    if (photos)
        photo.update(api, *photos, key, now);
    const bool painting = menu.page().kind == PageKind::paint || menu.page().kind == PageKind::mix;
    const bool pictured = photos && key && photo.ready();
    if (!painting && !pictured)
        return;

    const float span = (width + card_gap) * panel.scale;
    float left = panel.x + span;
    if (left + width * panel.scale > api.viewport_width)
        left = panel.x - span;
    if (left < 0)
        return;
    const Drawing d{api, std::round(left), panel.y, panel.scale, &type, true};
    if (painting)
        color_card(d, menu.paint.car, menu.preferences.opacity / 100.f);
    else
        car_card(d, *car, photo, menu.preferences.opacity / 100.f);
}

void Overlay::draw(const vise_draw_api_v1& api, Menu menu, std::uint64_t now) noexcept
{
    const bool changed = !visible || previous.page() != menu.page() ||
                         previous.navigator.levels_open() != menu.navigator.levels_open();
    if (changed)
        entered = now;
    if (changed || previous.row() != menu.row()) {
        moved = now;
        scroll_offset = changed ? 0.f
                                : std::clamp((menu.navigator.first() - previous.navigator.first()) * 7.f, -7.f, 7.f);
    }
    previous = menu;
    visible = true;

    const float slide = ease_out(now - entered, 140);
    const float pulse = ease_out(now - moved, 110);
    const float scale = std::min(api.viewport_width / 1600.f, api.viewport_height / 1080.f)
                        * menu.preferences.scale / 100.f;
    Drawing d{api, std::round(api.viewport_width * 0.025f - 9 * slide * scale),
              std::round(api.viewport_height * 0.13f), scale, &type, true};
    const int visible_rows = menu.visible_rows();
    const float bottom = list_top + row_height * visible_rows;
    const float footer_top = bottom + (menu.has_note() ? tool_note_height : 0);
    const float height = footer_top + 56;
    const float alpha = menu.preferences.opacity / 100.f;
    d.rect(3, 4, width + 1, height, {0.03f, 0.02f, 0.06f, 0.16f});
    d.gradient(0, header_height, width, height - header_height,
               {0.10f, 0.10f, 0.155f, alpha}, {0.22f, 0.14f, 0.25f, alpha});
    banner.draw(d);

    const auto trail = breadcrumb(menu);
    const float title_y = trail.length ? 120.f : 111.f;
    if (trail.length)
        d.text(trail.view(), 18, 99, 12, muted.alpha(0.85f), VISE_TEXT_ALIGN_LEFT, Face::body);
    Caption title;
    title.add(pages::view(menu, menu.page()).title);
    d.text(title.view(), 18, title_y, fitting(d, title.view(), 24, Face::display, 280), pink, VISE_TEXT_ALIGN_LEFT,
           Face::display);
    char position[16];
    std::snprintf(position, sizeof(position), "%d  /  %d", menu.row() + 1, menu.rows());
    d.text(menu.save_failed ? "Save failed" : position, 364, title_y, 16, menu.save_failed ? pink : muted,
           VISE_TEXT_ALIGN_RIGHT, Face::display);

    const bool clip = api.push_clip_rect && api.pop_clip_rect;
    if (clip)
        api.push_clip_rect(api.ctx, d.x, d.y + list_top * scale, width * scale, (bottom - list_top) * scale);
    const int first = menu.navigator.first();
    for (int i = 0; i < visible_rows; ++i) {
        const float y = list_top + row_height * i + (clip ? pulse * scroll_offset : 0);
        if (i)
            d.gradient(16, y, 350, 1, white.alpha(0.22f), white.alpha(0.03f));
        const int index = first + i;
        row_content(d, menu, pages::row(menu, menu.page(), index), index == menu.row(), y + row_height / 2, pulse);
    }
    if (clip)
        api.pop_clip_rect(api.ctx);
    if (visible_rows < menu.rows()) {
        const float unit = (bottom - list_top) / menu.rows();
        d.rect(375, list_top, 3, bottom - list_top, white.alpha(0.17f));
        d.rect(375, list_top + first * unit, 3, unit * visible_rows, pink);
    }
    const auto selected = menu.selected();
    if (menu.has_note())
        tool_note(d, menu, selected, bottom + tool_note_height / 2 + 3);
    footer(d, menu, selected, footer_top + 30);
    draw_card(api, menu, d, now);
    type.flush(api);
}

}
