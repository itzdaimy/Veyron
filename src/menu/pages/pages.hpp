#pragma once

#include "menu/model/row.hpp"
#include "gameplay/vehicle/speed/options.hpp"
#include "gameplay/weapons/catalog/weapons.hpp"

#include <cstdio>
#include <string_view>

namespace veyron {

struct Menu;
struct Search;

struct PageView {
    std::string_view title;
    int rows = 0;
};

namespace pages {

PageView view(const Menu& menu, PageId page) noexcept;
Row row(const Menu& menu, PageId page, int index) noexcept;

PageView home_view(const Menu& menu) noexcept;
Row home_row(const Menu& menu, int index) noexcept;
PageView menu_search_view(const Menu& menu) noexcept;
Row menu_search_row(const Menu& menu, int index) noexcept;
PageView player_view(const Menu& menu) noexcept;
Row player_row(const Menu& menu, int index) noexcept;
PageView movement_view(const Menu& menu) noexcept;
Row movement_row(const Menu& menu, int index) noexcept;
PageView abilities_view(const Menu& menu) noexcept;
Row abilities_row(const Menu& menu, int index) noexcept;
PageView police_view(const Menu& menu) noexcept;
Row police_row(const Menu& menu, int index) noexcept;
PageView money_view(const Menu& menu) noexcept;
Row money_row(const Menu& menu, int index) noexcept;
PageView animations_view(const Menu& menu) noexcept;
Row animations_row(const Menu& menu, int index) noexcept;
PageView animation_list_view(const Menu& menu, int kind) noexcept;
Row animation_list_row(const Menu& menu, int kind, int index) noexcept;
PageView animation_search_view(const Menu& menu) noexcept;
Row animation_search_row(const Menu& menu, int index) noexcept;
PageView outfits_view(const Menu& menu) noexcept;
Row outfits_row(const Menu& menu, int index) noexcept;
PageView saved_outfit_view(const Menu& menu, int number) noexcept;
Row saved_outfit_row(const Menu& menu, int number, int index) noexcept;
PageView outfit_name_view(const Menu& menu) noexcept;
Row outfit_name_row(const Menu& menu, int index) noexcept;
PageView bodyguards_view(const Menu& menu) noexcept;
Row bodyguards_row(const Menu& menu, int index) noexcept;
PageView vehicle_view(const Menu& menu) noexcept;
Row vehicle_row(const Menu& menu, int index) noexcept;
PageView garage_view(const Menu& menu) noexcept;
Row garage_row(const Menu& menu, int index) noexcept;
PageView saved_car_view(const Menu& menu, int number) noexcept;
Row saved_car_row(const Menu& menu, int number, int index) noexcept;
PageView car_name_view(const Menu& menu) noexcept;
Row car_name_row(const Menu& menu, int index) noexcept;
PageView customize_view(const Menu& menu) noexcept;
Row customize_row(const Menu& menu, int index) noexcept;
PageView paint_view(const Menu& menu) noexcept;
Row paint_row(const Menu& menu, int index) noexcept;
PageView mix_view(const Menu& menu) noexcept;
Row mix_row(const Menu& menu, int index) noexcept;
PageView parts_view(const Menu& menu) noexcept;
Row parts_row(const Menu& menu, int index) noexcept;
PageView part_group_view(const Menu& menu, int group) noexcept;
Row part_group_row(const Menu& menu, int group, int index) noexcept;
PageView part_slot_view(const Menu& menu, int slot) noexcept;
Row part_slot_row(const Menu& menu, int slot, int index) noexcept;
PageView stance_view(const Menu& menu) noexcept;
Row stance_row(const Menu& menu, int index) noexcept;
PageView lights_view(const Menu& menu) noexcept;
Row lights_row(const Menu& menu, int index) noexcept;
PageView plate_view(const Menu& menu) noexcept;
Row plate_row(const Menu& menu, int index) noexcept;
PageView plate_text_view(const Menu& menu) noexcept;
Row plate_text_row(const Menu& menu, int index) noexcept;
PageView performance_view(const Menu& menu) noexcept;
Row performance_row(const Menu& menu, int index) noexcept;
PageView autopilot_view(const Menu& menu) noexcept;
Row autopilot_row(const Menu& menu, int index) noexcept;
PageView speedometer_view(const Menu& menu) noexcept;
Row speedometer_row(const Menu& menu, int index) noexcept;
PageView spawn_view(const Menu& menu) noexcept;
Row spawn_row(const Menu& menu, int index) noexcept;
PageView search_view(const Menu& menu) noexcept;
Row search_row(const Menu& menu, int index) noexcept;
PageView favorites_view(const Menu& menu) noexcept;
Row favorites_row(const Menu& menu, int index) noexcept;
PageView recent_view(const Menu& menu) noexcept;
Row recent_row(const Menu& menu, int index) noexcept;
PageView classes_view(const Menu& menu) noexcept;
Row classes_row(const Menu& menu, int index) noexcept;
PageView class_cars_view(const Menu& menu, int type) noexcept;
Row class_cars_row(const Menu& menu, int type, int index) noexcept;
PageView spawn_options_view(const Menu& menu) noexcept;
Row spawn_options_row(const Menu& menu, int index) noexcept;
PageView weapons_view(const Menu& menu) noexcept;
Row weapons_row(const Menu& menu, int index) noexcept;
PageView loadouts_view(const Menu& menu) noexcept;
Row loadouts_row(const Menu& menu, int index) noexcept;
PageView weapon_kinds_view(const Menu& menu) noexcept;
Row weapon_kinds_row(const Menu& menu, int index) noexcept;
PageView weapon_list_view(const Menu& menu, int kind) noexcept;
Row weapon_list_row(const Menu& menu, int kind, int index) noexcept;
PageView gear_view(const Menu& menu) noexcept;
Row gear_row(const Menu& menu, int index) noexcept;
PageView teleport_view(const Menu& menu) noexcept;
Row teleport_row(const Menu& menu, int index) noexcept;
PageView places_view(const Menu& menu) noexcept;
Row places_row(const Menu& menu, int index) noexcept;
PageView place_list_view(const Menu& menu, int kind) noexcept;
Row place_list_row(const Menu& menu, int kind, int index) noexcept;
PageView place_search_view(const Menu& menu) noexcept;
Row place_search_row(const Menu& menu, int index) noexcept;
PageView locations_view(const Menu& menu) noexcept;
Row locations_row(const Menu& menu, int index) noexcept;
PageView saved_location_view(const Menu& menu, int number) noexcept;
Row saved_location_row(const Menu& menu, int number, int index) noexcept;
PageView location_name_view(const Menu& menu) noexcept;
Row location_name_row(const Menu& menu, int index) noexcept;
PageView camera_view(const Menu& menu) noexcept;
Row camera_row(const Menu& menu, int index) noexcept;
PageView world_view(const Menu& menu) noexcept;
Row world_row(const Menu& menu, int index) noexcept;
PageView profiles_view(const Menu& menu) noexcept;
Row profiles_row(const Menu& menu, int index) noexcept;
PageView profile_view(const Menu& menu, int number) noexcept;
Row profile_row(const Menu& menu, int number, int index) noexcept;
PageView profile_name_view(const Menu& menu) noexcept;
Row profile_name_row(const Menu& menu, int index) noexcept;
PageView settings_view(const Menu& menu) noexcept;
Row settings_row(const Menu& menu, int index) noexcept;
PageView controls_view(const Menu& menu) noexcept;
Row controls_row(const Menu& menu, int index) noexcept;
PageView update_view(const Menu& menu) noexcept;
Row update_row(const Menu& menu, int index) noexcept;

Row car_row(const Menu& menu, std::uint16_t vehicle) noexcept;
Row place_row(const Menu& menu, std::uint16_t place) noexcept;
Row toggle_row(const Menu& menu, Row row) noexcept;
Row search_field(const Search& search, std::string_view hint) noexcept;
void format_distance(Row& row, float meters, SpeedUnit unit) noexcept;
Icon weapon_icon(arsenal::Kind kind) noexcept;

template <typename... Args>
void format(Row& row, const char* pattern, Args... args) noexcept
{
    std::snprintf(row.value.data(), row.value.size(), pattern, args...);
}

}

}
