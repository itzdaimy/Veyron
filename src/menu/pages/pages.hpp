#pragma once

#include "menu/model/row.hpp"

#include <cstdio>
#include <string_view>

namespace veyron {

struct Menu;

struct PageView {
    std::string_view title;
    int rows = 0;
};

namespace pages {

PageView view(const Menu& menu, PageId page) noexcept;
Row row(const Menu& menu, PageId page, int index) noexcept;

PageView home_view(const Menu& menu) noexcept;
Row home_row(const Menu& menu, int index) noexcept;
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
PageView vehicle_view(const Menu& menu) noexcept;
Row vehicle_row(const Menu& menu, int index) noexcept;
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
PageView teleport_view(const Menu& menu) noexcept;
Row teleport_row(const Menu& menu, int index) noexcept;
PageView world_view(const Menu& menu) noexcept;
Row world_row(const Menu& menu, int index) noexcept;
PageView settings_view(const Menu& menu) noexcept;
Row settings_row(const Menu& menu, int index) noexcept;
PageView controls_view(const Menu& menu) noexcept;
Row controls_row(const Menu& menu, int index) noexcept;
PageView update_view(const Menu& menu) noexcept;
Row update_row(const Menu& menu, int index) noexcept;

Row car_row(const Menu& menu, std::uint16_t vehicle) noexcept;
Row toggle_row(const Menu& menu, Row row) noexcept;

template <typename... Args>
void format(Row& row, const char* pattern, Args... args) noexcept
{
    std::snprintf(row.value.data(), row.value.size(), pattern, args...);
}

}

}
