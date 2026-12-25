#pragma once

#include "model/command.hpp"
#include "model/navigator.hpp"
#include "model/row.hpp"
#include "gameplay/law/record/temper.hpp"
#include "gameplay/travel/places/nearest.hpp"
#include "gameplay/vehicle/catalog/search.hpp"
#include "gameplay/vehicle/customize/appearance.hpp"
#include "gameplay/vehicle/customize/lights.hpp"
#include "gameplay/vehicle/customize/paint/painter.hpp"
#include "gameplay/vehicle/customize/workshop/shelf.hpp"
#include "input/navigation.hpp"
#include "settings/garage/list.hpp"
#include "settings/locations/list.hpp"
#include "settings/outfits/list.hpp"
#include "settings/profiles/profile.hpp"
#include "update/status.hpp"

#include <array>
#include <string_view>
#include <type_traits>

namespace veyron {

inline constexpr char erase_only = '\x7f';

inline constexpr int first_profile_row = 4;
inline constexpr int first_car_row = 1;
inline constexpr int first_outfit_row = 2;
inline constexpr int first_location_row = 1;

struct TextInput {
    std::array<char, catalog::max_query + 1> text{};
    std::uint8_t length = 0;

    std::string_view query() const noexcept { return {text.data(), length}; }
};
static_assert(longest_name <= catalog::max_query);

struct Search : TextInput {
    std::array<std::uint16_t, catalog::max_results> results{};
    std::uint8_t count = 0;
};

struct PaintJob {
    CarColors car;
    std::uint8_t layer = 0;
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
    bool filming = false;
    bool flying = false;
    std::uint8_t guards = 0;
    bool freeze_world = false;
    LightSet lights = 0;
    std::uint8_t dirt = unknown_dirt;
    Temper current_temper = Temper::unknown;
    Temper picked_temper = Temper::unknown;
    std::optional<places::Spot> here;
    places::List place_list;
    Search search;
    Search animation_search;
    Search menu_search;
    Search place_search;
    TextInput profile_name;
    TextInput plate_input;
    TextInput car_name;
    TextInput outfit_name;
    TextInput location_name;
    ToolResult plate_problem = ToolResult::none;
    ToolResult parts_problem = ToolResult::none;
    ToolResult stance_problem = ToolResult::none;
    PaintJob paint;
    PartShelf shelf;
    Stance stance;
    GarageList garage;
    OutfitList outfits;
    LocationList locations;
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
    Temper temper() const noexcept { return picked_temper == Temper::unknown ? current_temper : picked_temper; }
    bool enabled(Toggle toggle) const noexcept { return (preferences.toggles & bit(toggle)) != 0; }
    bool downloading() const noexcept
    {
        return page().kind == PageKind::update && update.stage == update::Stage::downloading;
    }

    void home() noexcept;
    void opened() noexcept;
    void open_camera(ToolResult news) noexcept;
    void open_noclip() noexcept;
    void set_here(places::Spot spot) noexcept;
    void set_update(const update::Status& status) noexcept;
    void set_profiles(const ProfileList& list, ToolResult outcome, int saved) noexcept;
    void set_garage(const GarageList& list, ToolResult outcome, int chosen) noexcept;
    void set_outfits(const OutfitList& list, ToolResult outcome, int chosen) noexcept;
    void set_locations(const LocationList& list, ToolResult outcome, int chosen) noexcept;
    void set_shelf(const PartShelf& found, bool opened) noexcept;
    Command handle(Action action) noexcept;
    void type(char letter) noexcept;

private:
    struct SavedPages {
        PageKind list;
        PageKind item;
        PageKind name;
        int first_row;
    };

    static bool searches(PageKind kind) noexcept
    {
        return kind == PageKind::search || kind == PageKind::animation_search || kind == PageKind::menu_search ||
               kind == PageKind::place_search;
    }
    static bool takes_text(PageKind kind) noexcept
    {
        return searches(kind) || kind == PageKind::profile_name || kind == PageKind::plate_text ||
               kind == PageKind::car_name || kind == PageKind::outfit_name || kind == PageKind::location_name;
    }
    template <typename Self>
    static auto& input(Self& menu) noexcept
    {
        using Input = std::conditional_t<std::is_const_v<Self>, const TextInput, TextInput>;
        switch (menu.page().kind) {
        case PageKind::animation_search: return static_cast<Input&>(menu.animation_search);
        case PageKind::menu_search: return static_cast<Input&>(menu.menu_search);
        case PageKind::place_search: return static_cast<Input&>(menu.place_search);
        case PageKind::profile_name: return static_cast<Input&>(menu.profile_name);
        case PageKind::plate_text: return static_cast<Input&>(menu.plate_input);
        case PageKind::car_name: return static_cast<Input&>(menu.car_name);
        case PageKind::outfit_name: return static_cast<Input&>(menu.outfit_name);
        case PageKind::location_name: return static_cast<Input&>(menu.location_name);
        default: return static_cast<Input&>(menu.search);
        }
    }
    Command open(PageId target) noexcept;
    void enter(PageKind kind) noexcept;
    ToolResult blocked(PageKind target) const noexcept;
    Command choose_profile(ProfileAction action) noexcept;
    Command choose_car(GarageAction action) noexcept;
    Command choose_outfit(OutfitAction action) noexcept;
    Command choose_location(LocationAction action) noexcept;
    bool confirmed(bool deleting) noexcept;
    void show_saved(const SavedPages& pages, ToolResult outcome, bool finished, int chosen) noexcept;
    Command choose(const Row& row) noexcept;
    void adjust(const Row& row, int step, bool cycle) noexcept;
    void pin(const Row& entry) noexcept;
    Command choose_tool(const Row& row) noexcept;
    Command change_car(const Row& row, int step, bool cycle) noexcept;
    Command change_dirt(int step, bool cycle) noexcept;
    Command change_paint(PaintControl control, int step, bool cycle) noexcept;
    Command change_stance(StancePart part, int step, bool cycle) noexcept;
    Command save_plate() noexcept;
    void switch_option(SpawnOption option) noexcept;
    Command choose_update(const Row& row) noexcept;
    void open_update() noexcept;
    void refresh_search() noexcept;
};

}
