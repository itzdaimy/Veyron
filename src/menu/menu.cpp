#include "menu.hpp"
#include "pages/pages.hpp"
#include "search/index.hpp"
#include "gameplay/player/animations/catalog/animations.hpp"
#include "gameplay/travel/landmarks.hpp"
#include "gameplay/world/weather.hpp"

#include <algorithm>

namespace veyron {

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

static bool acts_while_sliding(Tool tool) noexcept
{
    return tool == Tool::set_dirt || tool == Tool::set_paint || tool == Tool::set_stance;
}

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

void Menu::enter(PageKind kind) noexcept
{
    while (selected().target.kind != kind && row() + 1 < rows())
        navigator.select(row() + 1, rows());
    navigator.open({kind});
}

void Menu::open_camera(ToolResult news) noexcept
{
    home();
    enter(PageKind::camera);
    result = news;
}

void Menu::open_noclip() noexcept
{
    home();
    enter(PageKind::player);
    enter(PageKind::movement);
    while (selected().tool != Tool::noclip && row() + 1 < rows())
        navigator.select(row() + 1, rows());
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
    case update::Problem::failed: return ToolResult::update_failed;
    default: return ToolResult::none;
    }
}

void Menu::set_here(places::Spot spot) noexcept
{
    here = spot;
    if (page().kind == PageKind::place_list && !place_list.sorted)
        places::fill(place_list, static_cast<places::Kind>(page().argument), here);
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
    } else if (status.problem != update::Problem::none &&
               (status.problem != before.problem || result == ToolResult::downloading)) {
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

void Menu::show_saved(const SavedPages& pages, ToolResult outcome, bool finished, int chosen) noexcept
{
    result = outcome;
    if (page().kind == pages.name && (finished || outcome == ToolResult::none))
        navigator.back();
    if (page().kind == pages.item && finished)
        navigator.back();
    if (page().kind == pages.list)
        navigator.select(chosen >= 0 ? pages.first_row + chosen : row(), rows());
}

void Menu::set_garage(const GarageList& list, ToolResult outcome, int chosen) noexcept
{
    garage = list;
    show_saved({PageKind::garage, PageKind::saved_car, PageKind::car_name, first_car_row}, outcome,
               outcome == ToolResult::car_renamed || outcome == ToolResult::car_deleted, chosen);
}

void Menu::set_outfits(const OutfitList& list, ToolResult outcome, int chosen) noexcept
{
    outfits = list;
    show_saved({PageKind::outfits, PageKind::saved_outfit, PageKind::outfit_name, first_outfit_row}, outcome,
               outcome == ToolResult::outfit_renamed || outcome == ToolResult::outfit_deleted, chosen);
}

void Menu::set_locations(const LocationList& list, ToolResult outcome, int chosen) noexcept
{
    locations = list;
    show_saved({PageKind::locations, PageKind::saved_location, PageKind::location_name, first_location_row}, outcome,
               outcome == ToolResult::location_renamed || outcome == ToolResult::location_deleted, chosen);
}

void Menu::set_shelf(const PartShelf& found, bool opened) noexcept
{
    shelf = found;
    int chosen = row();
    if (opened && page().kind == PageKind::part_slot) {
        const auto choices = shelf.choices.view();
        const auto on = std::find(choices.begin(), choices.end(), shelf.fitted);
        chosen = on == choices.end() ? 0 : 1 + static_cast<int>(on - choices.begin());
    }
    navigator.select(chosen, rows());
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
        if (acts_while_sliding(current.tool))
            return change_car(current, action == Action::left ? -1 : 1, false);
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
        else if (row.setting == Setting::speedometer)
            preferences.speedometer.shown = !preferences.speedometer.shown;
        else if (row.setting == Setting::freeze_world)
            freeze_world = !freeze_world;
        else if (row.setting == Setting::guard_god_mode)
            preferences.guards.god_mode = !preferences.guards.god_mode;
        return {};
    default:
        break;
    }
    if (row.update != UpdateChoice::none)
        return choose_update(row);
    if (row.profile != ProfileAction::none)
        return choose_profile(row.profile);
    if (row.garage != GarageAction::none)
        return choose_car(row.garage);
    if (row.outfit != OutfitAction::none)
        return choose_outfit(row.outfit);
    if (row.location != LocationAction::none)
        return choose_location(row.location);
    if (row.setting == Setting::reset) {
        auto kept = Preferences{};
        apply(kept, setup_of(preferences));
        kept.menu_key = preferences.menu_key;
        kept.loadouts = preferences.loadouts;
        kept.plate = preferences.plate;
        kept.speedometer = preferences.speedometer;
        kept.camera = preferences.camera;
        kept.noclip_speed = preferences.noclip_speed;
        kept.guards = preferences.guards;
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

ToolResult Menu::blocked(PageKind target) const noexcept
{
    switch (target) {
    case PageKind::plate_text: return plate_problem;
    case PageKind::paint:
    case PageKind::mix:
    case PageKind::parts: return parts_problem;
    case PageKind::stance: return stance_problem;
    default: return ToolResult::none;
    }
}

Command Menu::open(PageId target) noexcept
{
    if (const auto problem = blocked(target.kind); problem != ToolResult::none) {
        result = problem;
        return {};
    }
    const bool typed = takes_text(target.kind);
    if (typed && prompts != Prompts::keyboard) {
        if (target.kind == PageKind::profile_name) {
            profile_name = {};
            return choose_profile(ProfileAction::save_new);
        }
        result = searches(target.kind) ? ToolResult::needs_keyboard : ToolResult::typing_needs_keyboard;
        return {};
    }
    result = ToolResult::none;
    if (target.kind == PageKind::update) {
        open_update();
        return {};
    }
    if (!navigator.open(target))
        return {};
    if (target.kind == PageKind::place_list)
        places::fill(place_list, static_cast<places::Kind>(target.argument), here);
    else if (target.kind == PageKind::police)
        picked_temper = Temper::unknown;
    else if (target.kind == PageKind::profile_name)
        profile_name = {};
    else if (target.kind == PageKind::plate_text)
        fill(plate_input, preferences.plate.view());
    else if (target.kind == PageKind::car_name)
        fill(car_name, garage.at(target.argument) ? garage.at(target.argument)->name() : std::string_view{});
    else if (target.kind == PageKind::outfit_name)
        fill(outfit_name, outfits.at(target.argument) ? outfits.at(target.argument)->name() : std::string_view{});
    else if (target.kind == PageKind::location_name)
        fill(location_name, locations.at(target.argument) ? locations.at(target.argument)->name() : std::string_view{});
    else if (target.kind == PageKind::garage)
        return choose_car(GarageAction::refresh);
    else if (target.kind == PageKind::outfits)
        return choose_outfit(OutfitAction::refresh);
    else if (target.kind == PageKind::locations)
        return choose_location(LocationAction::refresh);
    else if (typed)
        refresh_search();
    return target.kind == PageKind::profiles ? choose_profile(ProfileAction::refresh) : Command{};
}

bool Menu::confirmed(bool deleting) noexcept
{
    if (!deleting || result == ToolResult::confirm_delete)
        return true;
    result = ToolResult::confirm_delete;
    return false;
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
    if (!confirmed(action == ProfileAction::remove))
        return {};
    Command command{Command::Kind::profile};
    command.profile = action;
    command.choice = chosen;
    return command;
}

Command Menu::choose_car(GarageAction action) noexcept
{
    if (!confirmed(action == GarageAction::remove))
        return {};
    Command command{Command::Kind::garage};
    command.garage = action;
    command.choice = page().kind == PageKind::garage ? -1 : page().argument;
    return command;
}

Command Menu::choose_outfit(OutfitAction action) noexcept
{
    if (!confirmed(action == OutfitAction::remove))
        return {};
    Command command{Command::Kind::outfit};
    command.outfit = action;
    command.choice = page().argument;
    return command;
}

Command Menu::choose_location(LocationAction action) noexcept
{
    if (!confirmed(action == LocationAction::remove))
        return {};
    Command command{Command::Kind::location};
    command.location = action;
    command.choice = page().argument;
    return command;
}

Command Menu::change_car(const Row& row, int step, bool cycle) noexcept
{
    result = ToolResult::none;
    if (row.tool == Tool::set_paint)
        return change_paint(row.paint, step, cycle);
    if (row.tool == Tool::set_stance)
        return change_stance(row.stance, step, cycle);
    return change_dirt(step, cycle);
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

Command Menu::change_paint(PaintControl control, int step, bool cycle) noexcept
{
    const bool mixing = control >= PaintControl::red;
    const auto layer = mixing ? std::size_t{paint.layer}
                              : static_cast<std::size_t>(control) - static_cast<std::size_t>(PaintControl::primary);
    auto& color = paint.car.colors[layer];
    if (mixing) {
        auto& channel = control == PaintControl::red ? color.red : control == PaintControl::green ? color.green : color.blue;
        channel = static_cast<std::uint8_t>(slide(channel, 5 * step, 0, 255, cycle));
    } else {
        const int named = find_color(color);
        const int next = !paint.car.known[layer] ? 0 : named < 0 ? closest_color(color)
                                                                 : turn(named, step, named_colors.size());
        color = named_colors[static_cast<std::size_t>(next)].color;
    }
    paint.car.known[layer] = true;
    Command command{Command::Kind::tool, Tool::set_paint};
    command.choice = static_cast<int>(layer);
    return command;
}

Command Menu::change_stance(StancePart part, int step, bool cycle) noexcept
{
    if (part == StancePart::preset) {
        const auto current = std::find_if(stance_presets.begin(), stance_presets.end(),
                                          [&](const StancePreset& preset) { return preset.stance == stance; });
        const int next = current == stance_presets.end()
                             ? 0 : turn(static_cast<int>(current - stance_presets.begin()), step, stance_presets.size());
        stance = stance_presets[static_cast<std::size_t>(next)].stance;
    } else if (part != StancePart::none) {
        const auto range = range_of(part);
        auto& value = stance.*member_of(part);
        value = static_cast<std::int16_t>(slide(value, range.step * step, range.lowest, range.highest, cycle));
    }
    return {Command::Kind::tool, Tool::set_stance};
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
    case Tool::place:
        command.choice = row.place;
        break;
    case Tool::saved_location:
        command.choice = page().argument;
        break;
    case Tool::reveal_map:
        if (result == ToolResult::revealing_map)
            return {};
        if (result != ToolResult::confirm_reveal) {
            result = ToolResult::confirm_reveal;
            return {};
        }
        break;
    case Tool::set_temper:
        if (temper() == Temper::unknown) {
            result = ToolResult::story_character_only;
            return {};
        }
        command.choice = static_cast<int>(temper());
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
    case Tool::set_paint:
    case Tool::set_stance:
        return change_car(row, 1, true);
    case Tool::fit_part:
        command.slot = row.slot;
        command.part = row.part;
        break;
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
    } else if (row.tool == Tool::set_temper) {
        if (temper() != Temper::unknown)
            picked_temper = static_cast<Temper>(turn(static_cast<int>(temper()), step, temper_names.size()));
        result = ToolResult::none;
    } else if (row.tool == Tool::hire_guard) {
        auto& kind = preferences.guards.kind;
        kind = static_cast<GuardKind>(turn(static_cast<int>(kind), step, guard_kind_names.size()));
        result = ToolResult::none;
    } else if (row.setting == Setting::guard_weapon) {
        auto& chosen = preferences.guards.weapon;
        chosen = static_cast<GuardWeapon>(turn(static_cast<int>(chosen), step, guard_weapon_names.size()));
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
    } else if (row.setting == Setting::speed_unit) {
        auto& unit = preferences.speedometer.unit;
        unit = static_cast<SpeedUnit>(turn(static_cast<int>(unit), step, unit_names.size()));
    } else if (row.setting == Setting::dash_spot) {
        auto& spot = preferences.speedometer.spot;
        spot = static_cast<DashSpot>(turn(static_cast<int>(spot), step, dash_spot_names.size()));
    } else if (row.setting == Setting::camera_speed) {
        preferences.camera.speed = next_level(camera_speeds, preferences.camera.speed, step, cycle);
    } else if (row.setting == Setting::noclip_speed) {
        preferences.noclip_speed = next_level(camera_speeds, preferences.noclip_speed, step, cycle);
    } else if (row.setting == Setting::camera_fov) {
        preferences.camera.fov = static_cast<std::uint8_t>(
            slide(preferences.camera.fov, 5 * step, narrowest_fov, widest_fov, cycle));
    } else if (row.setting == Setting::mix_layer) {
        paint.layer = static_cast<std::uint8_t>(turn(paint.layer, step, layer_names.size()));
        result = ToolResult::none;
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
    } else if (car_list() || page().kind == PageKind::animation_list ||
               page().kind == PageKind::place_list || page().kind == PageKind::part_slot || (typing() && row.kind != RowKind::field)) {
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
    case UpdateChoice::copy_link:
        return {Command::Kind::copy_link};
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
        menu_search.count = static_cast<std::uint8_t>(finder::search(menu_search.query(), here, menu_search.results));
    else if (page().kind == PageKind::animation_search)
        animation_search.count = static_cast<std::uint8_t>(
            animations::search(animation_search.query(), animation_search.results));
    else if (page().kind == PageKind::place_search)
        place_search.count = static_cast<std::uint8_t>(
            places::search(place_search.query(), here, place_search.results));
    else if (page().kind == PageKind::search)
        search.count = static_cast<std::uint8_t>(catalog::search(search.query(), search.results));
    result = ToolResult::none;
    navigator.select(rows() > 1 ? 1 : 0, rows());
}

}
