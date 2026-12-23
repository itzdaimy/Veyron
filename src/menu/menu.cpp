#include "menu.hpp"
#include "pages/pages.hpp"
#include "search/index.hpp"
#include "gameplay/player/animations/catalog/animations.hpp"
#include "gameplay/travel/landmarks.hpp"
#include "gameplay/world/weather.hpp"

#include <algorithm>

namespace veyron {

int Menu::rows() const noexcept
{
    return pages::view(*this, page()).rows;
}

Row Menu::selected() const noexcept
{
    return pages::row(*this, page(), row());
}

bool Menu::has_note() const noexcept
{
    return result != ToolResult::none || !selected().note.empty();
}

PageId Menu::source() const noexcept
{
    if (page().kind != PageKind::menu_search || row() == 0 || row() > menu_search.count)
        return page();
    return finder::entries()[menu_search.results[static_cast<std::size_t>(row() - 1)]].page;
}

bool Menu::car_list() const noexcept
{
    switch (page().kind) {
    case PageKind::class_cars:
    case PageKind::favorites:
    case PageKind::recent:
        return true;
    default:
        return false;
    }
}

void Menu::home() noexcept
{
    navigator.reset();
    navigator.select(1, rows());
    result = ToolResult::none;
}

void Menu::opened() noexcept
{
    home();
    if (update_offered || !preferences.updates || update.stage != update::Stage::available ||
        update.latest == preferences.skip_update)
        return;
    update_offered = true;
    open_update();
}

void Menu::open_update() noexcept
{
    if (navigator.open({PageKind::update}))
        navigator.select(1, rows());
}

static ToolResult update_result(update::Problem problem) noexcept
{
    switch (problem) {
    case update::Problem::cancelled: return ToolResult::update_cancelled;
    case update::Problem::damaged: return ToolResult::update_damaged;
    case update::Problem::blocked: return ToolResult::update_blocked;
    case update::Problem::network: return ToolResult::update_failed;
    default: return ToolResult::none;
    }
}

void Menu::set_update(const update::Status& status) noexcept
{
    const auto before = update;
    update = status;
    if (page().kind != PageKind::update)
        return;
    if (status.stage == update::Stage::downloading) {
        result = ToolResult::downloading;
        progress = status.progress;
    } else if (status.stage == update::Stage::installed && before.stage != update::Stage::installed) {
        result = ToolResult::update_installed;
    } else if (status.problem != update::Problem::none && status.problem != before.problem) {
        result = update_result(status.problem);
    } else if (result == ToolResult::downloading) {
        result = ToolResult::none;
    }
    navigator.select(row(), rows());
}

void Menu::set_profiles(const ProfileList& list, ToolResult outcome, int saved) noexcept
{
    profiles = list;
    result = outcome;
    const bool finished = (page().kind == PageKind::profile_name && outcome == ToolResult::profile_saved) ||
                          (page().kind == PageKind::profile && outcome == ToolResult::profile_deleted);
    if (finished)
        navigator.back();
    if (page().kind == PageKind::profiles)
        navigator.select(saved >= 0 ? first_profile_row + saved : row(), rows());
}

Command Menu::handle(Action action) noexcept
{
    const auto current = selected();
    switch (action) {
    case Action::none:
        return {};
    case Action::back:
        if (downloading())
            return {Command::Kind::cancel_update};
        result = ToolResult::none;
        if (!navigator.back())
            return {Command::Kind::close};
        return {};
    case Action::up:
    case Action::down:
        if (rows() > 1) {
            result = ToolResult::none;
            navigator.move(action == Action::up ? -1 : 1, rows(), true);
        }
        return {};
    case Action::left:
    case Action::right:
        if (current.tool == Tool::set_dirt)
            return change_dirt(action == Action::left ? -1 : 1, false);
        adjust(current, action == Action::left ? -1 : 1, false);
        return {};
    case Action::pin:
        pin(current);
        return {};
    case Action::select:
        return choose(current);
    }
    return {};
}

Command Menu::choose(const Row& row) noexcept
{
    switch (row.kind) {
    case RowKind::close:
        return {Command::Kind::close};
    case RowKind::link:
        return open(row.target);
    case RowKind::car:
        return {Command::Kind::spawn, Tool::none, 0, row.vehicle};
    case RowKind::toggle:
        if (row.tool != Tool::none)
            return choose_tool(row);
        if (row.toggle != Toggle::none)
            preferences.toggles ^= bit(row.toggle);
        else if (row.option != SpawnOption::none)
            switch_option(row.option);
        else if (row.setting == Setting::remember)
            preferences.remember_toggles = !preferences.remember_toggles;
        else if (row.setting == Setting::photos)
            preferences.photos = !preferences.photos;
        else if (row.setting == Setting::updates)
            preferences.updates = !preferences.updates;
        return {};
    default:
        break;
    }
    if (row.update != UpdateChoice::none)
        return choose_update(row);
    if (row.profile != ProfileAction::none)
        return choose_profile(row.profile);
    if (row.setting == Setting::reset) {
        auto kept = Preferences{};
        apply(kept, setup_of(preferences));
        kept.loadouts = preferences.loadouts;
        kept.plate = preferences.plate;
        kept.favorites = preferences.favorites;
        kept.recent = preferences.recent;
        preferences = kept;
        return {};
    }
    if (row.kind == RowKind::choice && row.setting != Setting::none) {
        adjust(row, 1, true);
        return {};
    }
    return row.tool == Tool::none ? Command{} : choose_tool(row);
}

static void fill(TextInput& input, std::string_view text) noexcept
{
    input = {};
    input.length = static_cast<std::uint8_t>(text.copy(input.text.data(), input.text.size() - 1));
}

Command Menu::open(PageId target) noexcept
{
    if (target.kind == PageKind::plate_text && plate_problem != ToolResult::none) {
        result = plate_problem;
        return {};
    }
    const bool typed = takes_text(target.kind);
    if (typed && prompts != Prompts::keyboard) {
        if (target.kind == PageKind::profile_name) {
            profile_name = {};
            return choose_profile(ProfileAction::save_new);
        }
        result = target.kind == PageKind::plate_text ? ToolResult::typing_needs_keyboard : ToolResult::needs_keyboard;
        return {};
    }
    result = ToolResult::none;
    if (target.kind == PageKind::update) {
        open_update();
        return {};
    }
    if (!navigator.open(target))
        return {};
    if (target.kind == PageKind::profile_name)
        profile_name = {};
    else if (target.kind == PageKind::plate_text)
        fill(plate_input, preferences.plate.view());
    else if (typed)
        refresh_search();
    return target.kind == PageKind::profiles ? choose_profile(ProfileAction::refresh) : Command{};
}

Command Menu::choose_profile(ProfileAction action) noexcept
{
    const int chosen = page().kind == PageKind::profile ? page().argument : -1;
    if (action == ProfileAction::load) {
        if (const auto* profile = profiles.at(chosen)) {
            apply(preferences, profile->setup);
            result = ToolResult::profile_loaded;
        }
        return {};
    }
    if (action == ProfileAction::remove && result != ToolResult::confirm_delete) {
        result = ToolResult::confirm_delete;
        return {};
    }
    Command command{Command::Kind::profile};
    command.profile = action;
    command.choice = chosen;
    return command;
}

Command Menu::change_dirt(int step, bool cycle) noexcept
{
    Command command{Command::Kind::tool, Tool::set_dirt};
    if (dirt != unknown_dirt) {
        const int next = dirt + step;
        dirt = static_cast<std::uint8_t>(cycle && next > dirtiest ? 0 : std::clamp(next, 0, int{dirtiest}));
        command.choice = dirt;
    }
    return command;
}

void Menu::switch_option(SpawnOption option) noexcept
{
    if (option == SpawnOption::custom_plate && !preferences.has(option)) {
        if (plate_problem != ToolResult::none || preferences.plate.empty()) {
            result = plate_problem != ToolResult::none ? plate_problem : ToolResult::type_plate_first;
            return;
        }
    }
    preferences.spawn_options ^= bit(option);
}

Command Menu::save_plate() noexcept
{
    if (page().kind == PageKind::plate_text) {
        const bool had_plate = !preferences.plate.empty();
        preferences.plate = clean_plate(plate_input.query());
        navigator.back();
        if (preferences.plate.empty()) {
            preferences.spawn_options &= static_cast<std::uint8_t>(~bit(SpawnOption::custom_plate));
            result = had_plate ? ToolResult::plate_removed : ToolResult::none;
            return {};
        }
    }
    return {Command::Kind::tool, Tool::set_plate};
}

Command Menu::choose_tool(const Row& row) noexcept
{
    Command command{Command::Kind::tool, row.tool};
    switch (row.tool) {
    case Tool::set_time:
        command.choice = hour;
        break;
    case Tool::set_weather:
        command.choice = weather;
        break;
    case Tool::location:
        command.choice = location;
        break;
    case Tool::set_wanted:
        if (enabled(Toggle::never_wanted)) {
            result = ToolResult::wanted_blocked;
            return {};
        }
        command.choice = stars;
        break;
    case Tool::everything_off: {
        Setup normal;
        normal.drive = preferences.drive;
        apply(preferences, normal);
        break;
    }
    case Tool::give_weapon:
        command.weapon = row.weapon;
        break;
    case Tool::set_dirt:
        return change_dirt(1, true);
    case Tool::set_plate:
        return save_plate();
    case Tool::switch_light:
        command.choice = static_cast<int>(row.light);
        break;
    case Tool::play_animation:
        command.animation = row.animation;
        break;
    case Tool::get_loadout:
    case Tool::save_loadout:
        command.choice = loadout;
        break;
    case Tool::add_money:
    case Tool::remove_money:
        command.kind = Command::Kind::money;
        command.account = account;
        command.dollars = row.tool == Tool::add_money ? money::amounts[amount] : -money::amounts[amount];
        break;
    default:
        break;
    }
    return command;
}

static int turn(int value, int step, std::size_t size) noexcept
{
    const int count = static_cast<int>(size);
    return (value + count + step) % count;
}

static int slide(int value, int step, int minimum, int maximum, bool cycle) noexcept
{
    const int next = value + step;
    return cycle && next > maximum ? minimum : std::clamp(next, minimum, maximum);
}

template <typename Value, std::size_t Size>
static Value next_level(const std::array<Value, Size>& levels, Value current, int step, bool cycle) noexcept
{
    const auto at = std::find(levels.begin(), levels.end(), current) - levels.begin();
    return levels[slide(static_cast<int>(at), step, 0, static_cast<int>(Size) - 1, cycle)];
}

void Menu::adjust(const Row& row, int step, bool cycle) noexcept
{
    if (row.tool == Tool::set_time) {
        hour = static_cast<std::uint8_t>(turn(hour, step, 24));
        result = ToolResult::none;
    } else if (row.tool == Tool::set_weather) {
        weather = static_cast<std::uint8_t>(turn(weather, step, weathers.size()));
        result = ToolResult::none;
    } else if (row.tool == Tool::location) {
        location = static_cast<std::uint8_t>(turn(location, step, landmarks.size()));
        result = ToolResult::none;
    } else if (row.tool == Tool::set_wanted) {
        stars = static_cast<std::uint8_t>(1 + turn(stars - 1, step, 6));
        result = ToolResult::none;
    } else if (row.setting == Setting::scale) {
        preferences.scale = static_cast<std::uint8_t>(slide(preferences.scale, 5 * step, 80, 125, cycle));
    } else if (row.setting == Setting::opacity) {
        preferences.opacity = static_cast<std::uint8_t>(slide(preferences.opacity, 5 * step, 60, 100, cycle));
    } else if (row.setting == Setting::run_speed) {
        preferences.run_speed = static_cast<std::uint16_t>(
            slide(preferences.run_speed, run_speed::step * step, run_speed::normal, run_speed::fastest, cycle));
    } else if (row.setting == Setting::damage) {
        preferences.weapons.damage = next_level(damage_levels, preferences.weapons.damage, step, cycle);
    } else if (row.setting == Setting::special_ammo) {
        preferences.weapons.ammo = next_level(special_ammos, preferences.weapons.ammo, step, cycle);
    } else if (row.setting == Setting::wind) {
        preferences.world.wind = next_level(wind_levels, preferences.world.wind, step, cycle);
    } else if (row.setting == Setting::slow_motion) {
        preferences.world.speed = next_level(speed_levels, preferences.world.speed, step, cycle);
    } else if (row.setting == Setting::traffic) {
        preferences.world.traffic = next_level(density_levels, preferences.world.traffic, step, cycle);
    } else if (row.setting == Setting::people) {
        preferences.world.people = next_level(density_levels, preferences.world.people, step, cycle);
    } else if (row.setting == Setting::engine_power) {
        preferences.tuning.power = next_level(power_levels, preferences.tuning.power, step, cycle);
    } else if (row.setting == Setting::top_speed) {
        preferences.tuning.top_speed = next_level(top_speed_levels, preferences.tuning.top_speed, step, cycle);
    } else if (row.setting == Setting::drive_style) {
        preferences.drive.style = next_level(drive_styles, preferences.drive.style, step, cycle);
    } else if (row.setting == Setting::drive_speed) {
        preferences.drive.speed = next_level(drive_speeds, preferences.drive.speed, step, cycle);
    } else if (row.setting == Setting::loadout) {
        loadout = static_cast<std::uint8_t>(turn(loadout, step, loadout_choices));
        result = ToolResult::none;
    } else if (row.setting == Setting::account) {
        account = static_cast<money::Account>(turn(static_cast<int>(account), step, money::accounts.size()));
        balance = money::unknown;
        result = ToolResult::none;
    } else if (row.setting == Setting::amount) {
        amount = static_cast<std::uint8_t>(turn(amount, step, money::amounts.size()));
        result = ToolResult::none;
    } else if (car_list() || page().kind == PageKind::animation_list || (typing() && row.kind != RowKind::field)) {
        result = ToolResult::none;
        navigator.move(step * Navigator::window, rows(), false);
    }
}

Command Menu::choose_update(const Row& row) noexcept
{
    switch (row.update) {
    case UpdateChoice::install:
        if (update.stage != update::Stage::available)
            return {};
        result = ToolResult::downloading;
        progress = 0;
        return {Command::Kind::update};
    case UpdateChoice::skip:
        preferences.skip_update = update.latest;
        [[fallthrough]];
    case UpdateChoice::later:
        result = ToolResult::none;
        navigator.back();
        return {};
    default:
        return {};
    }
}

void Menu::pin(const Row& entry) noexcept
{
    if (entry.kind != RowKind::car)
        return;
    auto& favorites = preferences.favorites;
    if (favorites.remove(entry.vehicle)) {
        result = ToolResult::unpinned;
        if (page().kind == PageKind::favorites)
            navigator.select(row(), rows());
    } else {
        result = favorites.add(entry.vehicle) ? ToolResult::pinned : ToolResult::favorites_full;
    }
}

void Menu::type(char letter) noexcept
{
    if (!typing())
        return;
    auto& query = input(*this);
    if (letter == '\b' || letter == erase_only) {
        if (!query.length) {
            if (letter == '\b') {
                navigator.back();
                result = ToolResult::none;
            }
            return;
        }
        query.text[--query.length] = 0;
    } else {
        const bool plate = page().kind == PageKind::plate_text;
        if (plate)
            letter = plate_letter(letter);
        if (!letter || query.length >= (plate ? PlateText::longest : catalog::max_query))
            return;
        query.text[query.length++] = letter;
    }
    refresh_search();
}

void Menu::refresh_search() noexcept
{
    if (page().kind == PageKind::menu_search)
        menu_search.count = static_cast<std::uint8_t>(finder::search(menu_search.query(), menu_search.results));
    else if (page().kind == PageKind::animation_search)
        animation_search.count = static_cast<std::uint8_t>(
            animations::search(animation_search.query(), animation_search.results));
    else if (page().kind == PageKind::search)
        search.count = static_cast<std::uint8_t>(catalog::search(search.query(), search.results));
    result = ToolResult::none;
    navigator.select(rows() > 1 ? 1 : 0, rows());
}

}
