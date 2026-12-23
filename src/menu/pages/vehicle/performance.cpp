#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row extra_rows[] = {
    {.label = "Drift mode", .icon = Icon::drift, .kind = RowKind::toggle, .toggle = Toggle::drift_mode,
     .note = "Less grip, so you slide through corners."},
    {.label = "Nitrous", .icon = Icon::bottle, .kind = RowKind::toggle, .toggle = Toggle::nitrous,
     .note = "Always full. Hold gas, press L3 or the horn."},
    {.label = "Bulletproof tires", .icon = Icon::tire, .kind = RowKind::toggle, .toggle = Toggle::bulletproof_tires,
     .note = "Your tires can't pop."},
    {.label = "Infinite fuel", .icon = Icon::fuel, .kind = RowKind::toggle, .toggle = Toggle::infinite_fuel,
     .note = "Keeps the tank full."}
};

PageView performance_view(const Menu&) noexcept
{
    return {"Performance", 2 + static_cast<int>(std::size(extra_rows))};
}

Row performance_row(const Menu& menu, int index) noexcept
{
    const auto& tuning = menu.preferences.tuning;
    switch (index) {
    case 0: {
        Row row{.label = "Engine power", .icon = Icon::bolt, .kind = RowKind::choice, .setting = Setting::engine_power,
                .note = "High power makes a car hard to control."};
        format(row, "%gx", tuning.power / 100.);
        return row;
    }
    case 1: {
        Row row{.label = "Top speed", .icon = Icon::gauge, .kind = RowKind::choice, .setting = Setting::top_speed,
                .note = "The game allows up to twice as fast."};
        format(row, tuning.top_speed ? "+%d%%" : "Normal", tuning.top_speed);
        return row;
    }
    default:
        return toggle_row(menu, extra_rows[index - 2]);
    }
}

}
