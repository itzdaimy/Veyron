#include "pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView view(const Menu& menu, PageId page) noexcept
{
    switch (page.kind) {
    case PageKind::home: return home_view(menu);
    case PageKind::menu_search: return menu_search_view(menu);
    case PageKind::player: return player_view(menu);
    case PageKind::movement: return movement_view(menu);
    case PageKind::abilities: return abilities_view(menu);
    case PageKind::police: return police_view(menu);
    case PageKind::money: return money_view(menu);
    case PageKind::animations: return animations_view(menu);
    case PageKind::animation_list: return animation_list_view(menu, page.argument);
    case PageKind::animation_search: return animation_search_view(menu);
    case PageKind::outfits: return outfits_view(menu);
    case PageKind::saved_outfit: return saved_outfit_view(menu, page.argument);
    case PageKind::outfit_name: return outfit_name_view(menu);
    case PageKind::bodyguards: return bodyguards_view(menu);
    case PageKind::vehicle: return vehicle_view(menu);
    case PageKind::garage: return garage_view(menu);
    case PageKind::saved_car: return saved_car_view(menu, page.argument);
    case PageKind::car_name: return car_name_view(menu);
    case PageKind::customize: return customize_view(menu);
    case PageKind::paint: return paint_view(menu);
    case PageKind::mix: return mix_view(menu);
    case PageKind::parts: return parts_view(menu);
    case PageKind::part_group: return part_group_view(menu, page.argument);
    case PageKind::part_slot: return part_slot_view(menu, page.argument);
    case PageKind::stance: return stance_view(menu);
    case PageKind::lights: return lights_view(menu);
    case PageKind::plate: return plate_view(menu);
    case PageKind::plate_text: return plate_text_view(menu);
    case PageKind::performance: return performance_view(menu);
    case PageKind::autopilot: return autopilot_view(menu);
    case PageKind::speedometer: return speedometer_view(menu);
    case PageKind::spawn: return spawn_view(menu);
    case PageKind::search: return search_view(menu);
    case PageKind::favorites: return favorites_view(menu);
    case PageKind::recent: return recent_view(menu);
    case PageKind::classes: return classes_view(menu);
    case PageKind::class_cars: return class_cars_view(menu, page.argument);
    case PageKind::spawn_options: return spawn_options_view(menu);
    case PageKind::weapons: return weapons_view(menu);
    case PageKind::loadouts: return loadouts_view(menu);
    case PageKind::weapon_kinds: return weapon_kinds_view(menu);
    case PageKind::weapon_list: return weapon_list_view(menu, page.argument);
    case PageKind::gear: return gear_view(menu);
    case PageKind::teleport: return teleport_view(menu);
    case PageKind::places: return places_view(menu);
    case PageKind::place_list: return place_list_view(menu, page.argument);
    case PageKind::place_search: return place_search_view(menu);
    case PageKind::world: return world_view(menu);
    case PageKind::locations: return locations_view(menu);
    case PageKind::saved_location: return saved_location_view(menu, page.argument);
    case PageKind::location_name: return location_name_view(menu);
    case PageKind::camera: return camera_view(menu);
    case PageKind::profiles: return profiles_view(menu);
    case PageKind::profile: return profile_view(menu, page.argument);
    case PageKind::profile_name: return profile_name_view(menu);
    case PageKind::settings: return settings_view(menu);
    case PageKind::controls: return controls_view(menu);
    case PageKind::update: return update_view(menu);
    }
    return {};
}

Row row(const Menu& menu, PageId page, int index) noexcept
{
    if (index < 0 || index >= view(menu, page).rows)
        return {};
    switch (page.kind) {
    case PageKind::home: return home_row(menu, index);
    case PageKind::menu_search: return menu_search_row(menu, index);
    case PageKind::player: return player_row(menu, index);
    case PageKind::movement: return movement_row(menu, index);
    case PageKind::abilities: return abilities_row(menu, index);
    case PageKind::police: return police_row(menu, index);
    case PageKind::money: return money_row(menu, index);
    case PageKind::animations: return animations_row(menu, index);
    case PageKind::animation_list: return animation_list_row(menu, page.argument, index);
    case PageKind::animation_search: return animation_search_row(menu, index);
    case PageKind::outfits: return outfits_row(menu, index);
    case PageKind::saved_outfit: return saved_outfit_row(menu, page.argument, index);
    case PageKind::outfit_name: return outfit_name_row(menu, index);
    case PageKind::bodyguards: return bodyguards_row(menu, index);
    case PageKind::vehicle: return vehicle_row(menu, index);
    case PageKind::garage: return garage_row(menu, index);
    case PageKind::saved_car: return saved_car_row(menu, page.argument, index);
    case PageKind::car_name: return car_name_row(menu, index);
    case PageKind::customize: return customize_row(menu, index);
    case PageKind::paint: return paint_row(menu, index);
    case PageKind::mix: return mix_row(menu, index);
    case PageKind::parts: return parts_row(menu, index);
    case PageKind::part_group: return part_group_row(menu, page.argument, index);
    case PageKind::part_slot: return part_slot_row(menu, page.argument, index);
    case PageKind::stance: return stance_row(menu, index);
    case PageKind::lights: return lights_row(menu, index);
    case PageKind::plate: return plate_row(menu, index);
    case PageKind::plate_text: return plate_text_row(menu, index);
    case PageKind::performance: return performance_row(menu, index);
    case PageKind::autopilot: return autopilot_row(menu, index);
    case PageKind::speedometer: return speedometer_row(menu, index);
    case PageKind::spawn: return spawn_row(menu, index);
    case PageKind::search: return search_row(menu, index);
    case PageKind::favorites: return favorites_row(menu, index);
    case PageKind::recent: return recent_row(menu, index);
    case PageKind::classes: return classes_row(menu, index);
    case PageKind::class_cars: return class_cars_row(menu, page.argument, index);
    case PageKind::spawn_options: return spawn_options_row(menu, index);
    case PageKind::weapons: return weapons_row(menu, index);
    case PageKind::loadouts: return loadouts_row(menu, index);
    case PageKind::weapon_kinds: return weapon_kinds_row(menu, index);
    case PageKind::weapon_list: return weapon_list_row(menu, page.argument, index);
    case PageKind::gear: return gear_row(menu, index);
    case PageKind::teleport: return teleport_row(menu, index);
    case PageKind::places: return places_row(menu, index);
    case PageKind::place_list: return place_list_row(menu, page.argument, index);
    case PageKind::place_search: return place_search_row(menu, index);
    case PageKind::world: return world_row(menu, index);
    case PageKind::locations: return locations_row(menu, index);
    case PageKind::saved_location: return saved_location_row(menu, page.argument, index);
    case PageKind::location_name: return location_name_row(menu, index);
    case PageKind::camera: return camera_row(menu, index);
    case PageKind::profiles: return profiles_row(menu, index);
    case PageKind::profile: return profile_row(menu, page.argument, index);
    case PageKind::profile_name: return profile_name_row(menu, index);
    case PageKind::settings: return settings_row(menu, index);
    case PageKind::controls: return controls_row(menu, index);
    case PageKind::update: return update_row(menu, index);
    }
    return {};
}

Row toggle_row(const Menu& menu, Row row) noexcept
{
    row.on = row.toggle != Toggle::none && menu.enabled(row.toggle);
    return row;
}

Row search_field(const Search& search, std::string_view hint) noexcept
{
    const auto query = search.query();
    Row row{.label = query.empty() ? hint : query, .icon = Icon::search, .kind = RowKind::field,
            .note = "Backspace on an empty search goes back."};
    if (search.count == search.results.size())
        format(row, "%d+ results", search.count);
    else if (!query.empty())
        format(row, search.count == 1 ? "%d result" : "%d results", search.count);
    return row;
}

Row car_row(const Menu& menu, std::uint16_t vehicle) noexcept
{
    Row row{.icon = Icon::car, .kind = RowKind::car, .vehicle = vehicle};
    if (const auto* entry = catalog::vehicle(vehicle)) {
        row.label = entry->name;
        row.pinned = menu.preferences.favorites.contains(vehicle);
        row.note = "Spawns it in front of you.";
    }
    return row;
}

}
