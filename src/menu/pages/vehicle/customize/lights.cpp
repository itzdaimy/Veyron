#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row light_rows[] = {
    {.label = "Headlights", .icon = Icon::headlight, .light = Light::headlights,
     .note = "Turn on, then off, to force them off."},
    {.label = "High beams", .icon = Icon::beam, .light = Light::high_beams,
     .note = "Turns the headlights on too."},
    {.label = "Hazards", .icon = Icon::hazard, .light = Light::hazards,
     .note = "Both indicators at once."},
    {.label = "Left indicator", .icon = Icon::turn_left, .light = Light::left_indicator},
    {.label = "Right indicator", .icon = Icon::turn_right, .light = Light::right_indicator},
    {.label = "Siren", .icon = Icon::siren, .light = Light::siren,
     .note = "Only for vehicles that have one."},
    {.label = "Lights only", .icon = Icon::muted, .light = Light::muted_siren,
     .note = "Keeps the siren lights, without the sound."}
};

PageView lights_view(const Menu&) noexcept
{
    return {"Lights & sirens", static_cast<int>(std::size(light_rows))};
}

Row lights_row(const Menu& menu, int index) noexcept
{
    auto row = light_rows[index];
    row.kind = RowKind::toggle;
    row.tool = Tool::switch_light;
    row.on = (menu.lights & bit(row.light)) != 0;
    return row;
}

}
