#pragma once

#include "model/command.hpp"
#include "model/navigator.hpp"
#include "model/row.hpp"
#include "gameplay/vehicle/catalog/search.hpp"
#include "gameplay/vehicle/customize/appearance.hpp"
#include "gameplay/vehicle/customize/lights.hpp"
#include "input/navigation.hpp"
#include "settings/profiles/profile.hpp"
#include "update/status.hpp"

#include <array>
#include <string_view>
#include <type_traits>

namespace veyron {

inline constexpr char erase_only = '\x7f';

inline constexpr int first_profile_row = 4;

struct TextInput {
    std::array<char, catalog::max_query + 1> text{};
    std::uint8_t length = 0;

    std::string_view query() const noexcept { return {text.data(), length}; }
};
static_assert(longest_profile_name <= catalog::max_query);

struct Search : TextInput {
    std::array<std::uint16_t, catalog::max_results> results{};
    std::uint8_t count = 0;
};

struct Menu {
    Menu() noexcept { home(); }

    Navigator navigator;
    Preferences preferences;
    Prompts prompts = Prompts::keyboard;
    bool save_failed = false;
    std::uint8_t hour = 12;
    std::uint8_t weather = 0;
    std::uint8_t location = 0;
    std::uint8_t stars = 1;
    money::Account account = money::Account::wallet;
    std::uint8_t amount = 0;
    std::int64_t balance = money::unknown;
    ToolResult result = ToolResult::none;
    std::uint8_t progress = 0;
    std::uint16_t spawned = catalog::no_vehicle;
    std::uint8_t loadout = 0;
    std::uint32_t weapon = 0;
    std::uint8_t arrived = 0;
    std::uint8_t expected = 0;
    bool driving = false;
    LightSet lights = 0;
    std::uint8_t dirt = unknown_dirt;
    Search search;
    Search animation_search;
    Search menu_search;
    TextInput profile_name;
    TextInput plate_input;
    ToolResult plate_problem = ToolResult::none;
    ProfileList profiles;
    update::Status update;
    bool update_offered = false;

    PageId page() const noexcept { return navigator.page(); }
    int row() const noexcept { return navigator.row(); }
    int rows() const noexcept;
    int visible_rows() const noexcept { return rows() > Navigator::window ? Navigator::window : rows(); }
    Row selected() const noexcept;
    bool has_note() const noexcept;
    bool typing() const noexcept { return takes_text(page().kind); }
    std::string_view query() const noexcept { return input(*this).query(); }
    PageId source() const noexcept;
    bool car_list() const noexcept;
    bool enabled(Toggle toggle) const noexcept { return (preferences.toggles & bit(toggle)) != 0; }
    bool downloading() const noexcept
    {
        return page().kind == PageKind::update && update.stage == update::Stage::downloading;
    }

    void home() noexcept;
    void opened() noexcept;
    void set_update(const update::Status& status) noexcept;
    void set_profiles(const ProfileList& list, ToolResult outcome, int saved) noexcept;
    Command handle(Action action) noexcept;
    void type(char letter) noexcept;

private:
    static bool takes_text(PageKind kind) noexcept
    {
        return kind == PageKind::search || kind == PageKind::animation_search || kind == PageKind::menu_search ||
               kind == PageKind::profile_name || kind == PageKind::plate_text;
    }
    template <typename Self>
    static auto& input(Self& menu) noexcept
    {
        using Input = std::conditional_t<std::is_const_v<Self>, const TextInput, TextInput>;
        switch (menu.page().kind) {
        case PageKind::animation_search: return static_cast<Input&>(menu.animation_search);
        case PageKind::menu_search: return static_cast<Input&>(menu.menu_search);
        case PageKind::profile_name: return static_cast<Input&>(menu.profile_name);
        case PageKind::plate_text: return static_cast<Input&>(menu.plate_input);
        default: return static_cast<Input&>(menu.search);
        }
    }
    Command open(PageId target) noexcept;
    Command choose_profile(ProfileAction action) noexcept;
    Command choose(const Row& row) noexcept;
    void adjust(const Row& row, int step, bool cycle) noexcept;
    void pin(const Row& entry) noexcept;
    Command choose_tool(const Row& row) noexcept;
    Command change_dirt(int step, bool cycle) noexcept;
    Command save_plate() noexcept;
    void switch_option(SpawnOption option) noexcept;
    Command choose_update(const Row& row) noexcept;
    void open_update() noexcept;
    void refresh_search() noexcept;
};

}
