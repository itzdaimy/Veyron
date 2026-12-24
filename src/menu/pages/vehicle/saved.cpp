#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row car_actions[] = {
    {.label = "Spawn", .icon = Icon::car, .note = "Spawns it with everything on it.", .garage = GarageAction::spawn},
    {.label = "Put on this car", .icon = Icon::brush, .note = "For the same model as the saved car.",
     .garage = GarageAction::put_on},
    {.label = "Save over it", .icon = Icon::save, .note = "Replaces it with the car you're in.",
     .garage = GarageAction::replace},
    {.label = "Rename", .icon = Icon::pencil, .kind = RowKind::link, .target = {PageKind::car_name}},
    {.label = "Delete", .icon = Icon::trash, .note = "Deletes the file too.", .garage = GarageAction::remove}
};

PageView garage_view(const Menu& menu) noexcept
{
    return {"My garage", first_car_row + (menu.garage.count ? menu.garage.count : 1)};
}

Row garage_row(const Menu& menu, int index) noexcept
{
    if (index < first_car_row)
        return {.label = "Save this car", .icon = Icon::save, .note = "Keeps its paint, parts, stance and plate.",
                .garage = GarageAction::park};
    const int number = index - first_car_row;
    const auto* car = menu.garage.at(number);
    if (!car)
        return {.label = "No saved cars yet", .icon = Icon::house, .kind = RowKind::info,
                .note = "Get in a car and save it."};
    return {.label = car->name(), .icon = Icon::car, .kind = RowKind::link,
            .target = {PageKind::saved_car, static_cast<std::uint8_t>(number)}, .vehicle = car->vehicle,
            .detail = car->plate.view()};
}

PageView saved_car_view(const Menu& menu, int number) noexcept
{
    const auto* car = menu.garage.at(number);
    return car ? PageView{car->name(), static_cast<int>(std::size(car_actions))} : PageView{"Saved car", 1};
}

Row saved_car_row(const Menu& menu, int number, int index) noexcept
{
    const auto* car = menu.garage.at(number);
    if (!car)
        return {.label = "This car is gone", .icon = Icon::blank, .kind = RowKind::info};
    auto row = car_actions[index];
    row.vehicle = car->vehicle;
    if (row.kind == RowKind::link)
        row.target.argument = static_cast<std::uint8_t>(number);
    return row;
}

PageView car_name_view(const Menu&) noexcept
{
    return {"Rename", 1};
}

Row car_name_row(const Menu& menu, int) noexcept
{
    const auto name = menu.car_name.query();
    return {.label = name.empty() ? "Type a name" : name, .icon = Icon::pencil, .kind = RowKind::field,
            .note = "Letters, digits, spaces, - and '.", .garage = GarageAction::rename};
}

}
