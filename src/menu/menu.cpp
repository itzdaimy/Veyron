#include "menu.hpp"
#include "pages/pages.hpp"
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
        if (row.target.kind == PageKind::search && prompts != Prompts::keyboard) {
            result = ToolResult::needs_keyboard;
            return {};
        }
        result = ToolResult::none;
        if (row.target.kind == PageKind::update) {
            open_update();
            return {};
        }
        if (navigator.open(row.target) && row.target.kind == PageKind::search)
            refresh_search();
        return {};
    case RowKind::car:
        return {Command::Kind::spawn, Tool::none, 0, row.vehicle};
    case RowKind::toggle:
        if (row.toggle != Toggle::none)
            preferences.toggles ^= bit(row.toggle);
        else if (row.option != SpawnOption::none)
            preferences.spawn_options ^= bit(row.option);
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
    if (row.setting == Setting::reset) {
        auto kept = Preferences{};
        kept.toggles = preferences.toggles;
        kept.run_speed = preferences.run_speed;
        kept.weapons = preferences.weapons;
        kept.world = preferences.world;
        kept.favorites = preferences.favorites;
        kept.recent = preferences.recent;
        preferences = kept;
        return {};
    }
    if (row.kind == RowKind::choice && row.setting != Setting::none) {
        adjust(row, 1, true);
        return {};
    }
    return row.tool == Tool::none ? Command{} : choose_tool(row.tool);
}

Command Menu::choose_tool(Tool tool) noexcept
{
    Command command{Command::Kind::tool, tool};
    switch (tool) {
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
    case Tool::add_money:
    case Tool::remove_money:
        command.kind = Command::Kind::money;
        command.account = account;
        command.dollars = tool == Tool::add_money ? money::amounts[amount] : -money::amounts[amount];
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
    } else if (row.setting == Setting::account) {
        account = static_cast<money::Account>(turn(static_cast<int>(account), step, money::accounts.size()));
        balance = money::unknown;
        result = ToolResult::none;
    } else if (row.setting == Setting::amount) {
        amount = static_cast<std::uint8_t>(turn(amount, step, money::amounts.size()));
        result = ToolResult::none;
    } else if (car_list() || (typing() && row.kind == RowKind::car)) {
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
    auto& query = search;
    if (letter == '\b' || letter == erase_only) {
        if (!query.length) {
            if (letter == '\b') {
                navigator.back();
                result = ToolResult::none;
            }
            return;
        }
        query.text[--query.length] = 0;
    } else if (query.length < catalog::max_query) {
        query.text[query.length++] = letter;
    } else {
        return;
    }
    refresh_search();
}

void Menu::refresh_search() noexcept
{
    search.count = static_cast<std::uint8_t>(catalog::search(search.query(), search.results));
    result = ToolResult::none;
    navigator.select(search.count ? 1 : 0, rows());
}

}
