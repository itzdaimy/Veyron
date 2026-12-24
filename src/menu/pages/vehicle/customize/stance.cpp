#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row stance_rows[] = {
    {.label = "Preset", .icon = Icon::stance, .stance = StancePart::preset,
     .note = "Stays until you change another car."},
    {.label = "Front height", .icon = Icon::height, .stance = StancePart::front_height,
     .note = "Lower than stock is below zero."},
    {.label = "Rear height", .icon = Icon::height, .stance = StancePart::rear_height,
     .note = "Lower than stock is below zero."},
    {.label = "Front camber", .icon = Icon::camber, .stance = StancePart::front_camber,
     .note = "Below zero tilts the top inward."},
    {.label = "Rear camber", .icon = Icon::camber, .stance = StancePart::rear_camber,
     .note = "Below zero tilts the top inward."},
    {.label = "Front width", .icon = Icon::track, .stance = StancePart::front_width,
     .note = "How far the wheels stick out."},
    {.label = "Rear width", .icon = Icon::track, .stance = StancePart::rear_width,
     .note = "How far the wheels stick out."}
};

PageView stance_view(const Menu&) noexcept
{
    return {"Stance", static_cast<int>(std::size(stance_rows))};
}

Row stance_row(const Menu& menu, int index) noexcept
{
    auto row = stance_rows[index];
    row.kind = RowKind::choice;
    row.tool = Tool::set_stance;
    if (row.stance == StancePart::preset) {
        const auto preset = std::find_if(stance_presets.begin(), stance_presets.end(),
                                         [&](const StancePreset& known) { return known.stance == menu.stance; });
        format(row, "%s", preset == stance_presets.end() ? "Custom" : preset->name.data());
        return row;
    }
    const int value = menu.stance.*member_of(row.stance);
    const bool angle = row.stance == StancePart::front_camber || row.stance == StancePart::rear_camber;
    format(row, value ? angle ? "%+d\xC2\xB0" : "%+d mm" : angle ? "%d\xC2\xB0" : "%d mm", value);
    return row;
}

}
