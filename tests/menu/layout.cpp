#include "screens/screen.hpp"

#include "gameplay/player/animations/catalog/animations.hpp"
#include "menu/render/symbols.hpp"
#include "preview/store/locate.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>

namespace {

using namespace screens;

void icon_sheet()
{
    constexpr int count = static_cast<int>(Icon::blank);
    constexpr int columns = 11;
    constexpr int rows = (count + columns - 1) / columns;
    constexpr int cell = 144;
    Bitmap image(columns * cell, rows * cell);
    Graphics graphics(&image);
    SolidBrush background(Color(255, 44, 34, 60));
    graphics.FillRectangle(&background, 0, 0, static_cast<INT>(image.GetWidth()), static_cast<INT>(image.GetHeight()));
    Frame frame{graphics, 9500, 3000};
    auto api = renderer(frame);
    graphics.TranslateTransform(0, -400);
    ui::Typesetter type;
    for (int i = 0; i < count; ++i) {
        const float left = static_cast<float>(i % columns * cell);
        const float top = static_cast<float>(400 + i / columns * cell);
        for (const auto& [scale, x, y] : {std::array{3.f, 50.f, 60.f}, std::array{1.f, 116.f, 36.f},
                                          std::array{4 / 3.f, 116.f, 88.f}}) {
            const ui::Drawing d{api, left, top, scale, &type};
            ui::row_icon(d, static_cast<Icon>(i), x / scale, y / scale, ui::white);
        }
    }
    const ui::Drawing d{api, 0, 0, 1, &type};
    for (const auto& animation : animations::all())
        check(d.measure(animation.name, animation.name.size() > 22 ? 17.f : 20.f, ui::Face::strong) <= 290,
              "An animation name is too long");
    type.flush(api);
    frame.present();
    check(frame.labels == 3 * count, "An icon could not be drawn");
    type.release(api);
    check(image.Save(L"icons.png", &png) == Ok, "Icon sheet save failed");
}

void test_long_session()
{
    Bitmap image(1600, 1000);
    Graphics graphics(&image);
    Frame frame{graphics, 2560, 1440};
    frame.right = 0.62f;
    frame.others = live_canvas_limit - 4;
    auto api = renderer(frame);
    Overlay overlay(banner_path, photo_source());
    Menu menu;
    menu.preferences.scale = 125;
    std::uint64_t now = 0;
    const auto frames = [&](int count) {
        for (int i = 0; i < count; ++i) {
            overlay.draw(api, menu, now += 16);
            frame.present(false);
        }
    };
    const auto settled = [&] {
        for (int i = 0; i < 400; ++i) {
            frame.fallback_labels = 0;
            frame.photo_draws = 0;
            render(overlay, api, frame, menu, now += 16);
            if (!shows_card(menu) || frame.photo_draws)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        check(!frame.fallback_labels, "Text fell back to the default font in a long session");
        check(!shows_card(menu) || frame.photo_draws, "Photo card missing in a long session");
    };

    for (int page = 0; page < 8; ++page) {
        menu.handle(Action::select);
        frames(3);
        settled();
        menu.handle(Action::back);
        menu.handle(Action::down);
        frames(3);
    }
    menu.home();
    menu.handle(Action::down);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::select);
    for (int i = 0; i < 3; ++i)
        menu.handle(Action::down);
    menu.handle(Action::select);
    for (int group = 0; group < 5; ++group) {
        menu.handle(Action::select);
        settled();
        for (int car = 1; car < menu.rows(); ++car) {
            menu.handle(Action::down);
            frames(2);
        }
        settled();
        menu.handle(Action::back);
        menu.handle(Action::down);
    }
    menu.handle(Action::select);
    menu.handle(Action::down);
    settled();
    check(frame.peak <= 4, "Veyron used more than four canvases in a long session");
    overlay.hide(api);
    check(frame.canvases.empty(), "Canvases were not released after a long session");
}

void test_banner()
{
    const auto path = std::filesystem::temp_directory_path() /
        ("Veyron-banner-" + std::to_string(GetCurrentProcessId()) + ".png");
    {
        Bitmap bands(160, 90);
        Graphics g(&bands);
        g.Clear(Color(0, 0, 255));
        SolidBrush red(Color(255, 0, 0));
        g.FillRectangle(&red, 0, 20, 160, 40);
        check(bands.Save(path.c_str(), &png) == Ok, "Cannot write banner fixture");
    }
    Overlay overlay(path);
    check(std::filesystem::remove(path), "Banner file still locked");
    Bitmap bitmap(500, 500);
    Graphics graphics(&bitmap);
    Frame frame{graphics, 1920, 1080};
    auto api = renderer(frame);
    frame.reject_upload = true;
    render(overlay, api, frame, {}, 1);
    render(overlay, api, frame, {}, 2);
    check(frame.canvases.empty() && frame.uploads == 1 && !frame.draws && frame.fallback_labels,
          "Upload fallback failed");
    overlay.hide(api);
    frame.reject_upload = false;
    frame.fallback_labels = 0;
    render(overlay, api, frame, {}, 3);
    check(frame.draws == 1 && !frame.fallback_labels, "Reopen did not retry canvases");
    const auto& photo = frame.canvases.at(frame.banner);
    for (unsigned y : {5u, photo.height - 6}) {
        const auto i = (y * photo.width + photo.width * 3 / 4) * 4;
        check(photo.pixels[i + 2] > 245 && photo.pixels[i] < 10, "Wrong banner crop or colors");
    }
    overlay.hide(api);
    Overlay missing(path);
    render(missing, api, frame, {}, 4);
    const auto& builtin = frame.canvases.at(frame.banner);
    const auto sky = (5 * builtin.width + builtin.width * 3 / 4) * 4;
    const auto horizon = ((builtin.height - 6) * builtin.width + builtin.width * 3 / 4) * 4;
    check(frame.draws == 2 && builtin.pixels[sky + 3] == 255 && builtin.pixels[sky] > builtin.pixels[sky + 2] &&
          builtin.pixels[horizon + 2] > builtin.pixels[horizon],
          "Missing banner should use the built-in harbor header");
    missing.hide(api);
    check(frame.canvases.empty(), "Fallback canvases were not released");
}

}

int wmain(int argc, wchar_t** argv)
{
    GdiplusStartupInput input;
    ULONG_PTR token{};
    check(GdiplusStartup(&token, &input, nullptr) == Ok, "GDI+ failed to start");
    test_banner();
    icon_sheet();
    if (argc > 1)
        banner_path = argv[1];
    real_photos = !preview::find_store({}).empty();
    std::puts(real_photos ? "previews use the game's photos" : "previews use synthetic photos");
    test_long_session();
    Menu menu;
    snapshot(1920, 1080, menu, L"home.png", true);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"player.png", false);
    menu.handle(Action::down);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"toggles.png", false);
    menu.handle(Action::down);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.preferences.run_speed = 175;
    snapshot(1920, 1080, menu, L"movement.png", true);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"abilities.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.result = ToolResult::checking;
    menu.progress = 60;
    snapshot(1920, 1080, menu, L"checking.png", false);
    menu.result = ToolResult::none;
    menu.handle(Action::down);
    menu.stars = 3;
    snapshot(1920, 1080, menu, L"police.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.balance = 112'345;
    menu.amount = 6;
    snapshot(1920, 1080, menu, L"money.png", false);
    menu.balance = 999'999'999;
    menu.account = money::Account::bank;
    for (int i = 0; i < 3; ++i)
        menu.handle(Action::down);
    menu.result = ToolResult::money_changed;
    snapshot(1920, 1080, menu, L"money-added.png", true);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"animations.png", false);
    menu.handle(Action::down);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"dances.png", true);
    menu.result = ToolResult::performing;
    snapshot(1920, 1080, menu, L"dancing.png", false);
    menu.handle(Action::back);
    for (int i = 0; i < 5; ++i)
        menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"animation-kinds.png", false);
    menu.handle(Action::up);
    menu.handle(Action::up);
    menu.handle(Action::up);
    menu.handle(Action::up);
    menu.handle(Action::up);
    menu.handle(Action::up);
    menu.handle(Action::select);
    for (const char letter : std::string_view("phone selfie"))
        menu.type(letter);
    snapshot(1920, 1080, menu, L"animation-search.png", true);
    menu.handle(Action::back);
    menu.handle(Action::back);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.preferences.toggles |= bit(Toggle::infinite_ammo);
    menu.preferences.weapons = {10, SpecialAmmo::explosive};
    snapshot(1920, 1080, menu, L"weapons.png", false);
    menu.handle(Action::select);
    menu.preferences.loadouts[0] = presets[0].loadout;
    snapshot(1920, 1080, menu, L"loadout.png", true);
    for (int i = 0; i < 5; ++i)
        menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"loadout-weapons.png", false);
    menu.loadout = 4;
    menu.handle(Action::back);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"loadout-preset.png", false);
    menu.handle(Action::down);
    menu.result = ToolResult::fetching;
    menu.progress = 45;
    snapshot(1920, 1080, menu, L"fetching.png", false);
    menu.result = ToolResult::loadout_partial;
    menu.arrived = 5;
    menu.expected = 6;
    snapshot(1920, 1080, menu, L"loadout-partial.png", true);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    for (int i = 0; i < 6; ++i)
        menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"weapon-kinds.png", false);
    menu.handle(Action::back);
    menu.handle(Action::select);
    for (int i = 0; i < 3; ++i)
        menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"shotguns.png", true);
    menu.result = ToolResult::weapon_ready;
    menu.weapon = menu.selected().weapon;
    snapshot(1920, 1080, menu, L"weapon-ready.png", false);
    menu.handle(Action::back);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"gear.png", false);
    menu.handle(Action::up);
    snapshot(1920, 1080, menu, L"gear-armor.png", true);
    menu.handle(Action::back);
    menu.handle(Action::up);
    menu.handle(Action::up);
    menu.handle(Action::up);
    snapshot(1920, 1080, menu, L"weapons-ammo.png", true);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"vehicle.png", false);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.dirt = 4;
    menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"customize.png", false);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.preferences.plate = clean_plate("LEONIDA");
    menu.preferences.spawn_options |= bit(SpawnOption::custom_plate);
    menu.result = ToolResult::plate_set;
    snapshot(1920, 1080, menu, L"plate.png", false);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"plate-typing.png", false);
    menu.handle(Action::back);
    menu.handle(Action::back);
    menu.handle(Action::up);
    menu.handle(Action::up);
    menu.handle(Action::select);
    menu.lights = bit(Light::headlights) | bit(Light::hazards);
    menu.handle(Action::down);
    menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"lights.png", true);
    for (int i = 0; i < 4; ++i)
        menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"sirens.png", false);
    menu.handle(Action::back);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.preferences.tuning = {1000, 100};
    snapshot(1920, 1080, menu, L"performance.png", true);
    menu.preferences.toggles |= bit(Toggle::nitrous);
    menu.handle(Action::down);
    menu.handle(Action::down);
    menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"performance-extras.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.preferences.drive = {DriveStyle::fast, 120};
    menu.handle(Action::up);
    snapshot(1920, 1080, menu, L"autopilot.png", false);
    menu.handle(Action::down);
    menu.driving = true;
    menu.result = ToolResult::driving;
    snapshot(1920, 1080, menu, L"driving.png", true);
    menu.driving = false;
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.result = ToolResult::no_vehicle;
    snapshot(1280, 720, menu, L"on-foot.png", true);
    menu.prompts = Prompts::playstation;
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::down);
    menu.handle(Action::right);
    menu.handle(Action::right);
    snapshot(1920, 1080, menu, L"teleport.png", true);
    menu.result = ToolResult::checking;
    menu.progress = 40;
    snapshot(1920, 1080, menu, L"teleporting.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.hour = 19;
    snapshot(2560, 1440, menu, L"time.png", false);
    menu.result = ToolResult::time_set;
    snapshot(1920, 1080, menu, L"applied.png", false);
    menu.handle(Action::down);
    menu.handle(Action::down);
    menu.weather = 7;
    snapshot(1920, 1080, menu, L"weather.png", true);
    menu.preferences.world = {6, 25, 300, 25};
    for (int i = 0; i < 5; ++i)
        menu.handle(Action::down);
    snapshot(1920, 1080, menu, L"world.png", false);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    snapshot(1920, 1080, menu, L"settings.png", false);
    menu.preferences = {125, 60};
    menu.handle(Action::up);
    menu.prompts = Prompts::keyboard;
    snapshot(2560, 1440, menu, L"reset.png", true);
    menu.handle(Action::back);
    menu.handle(Action::down);
    menu.handle(Action::select);
    menu.handle(Action::up);
    menu.prompts = Prompts::xbox;
    snapshot(1280, 720, menu, L"controls.png", false);
    menu.prompts = Prompts::nintendo;
    menu.preferences = {80, 100};
    snapshot(3440, 1440, menu, L"ultrawide.png", true);

    Menu garage;
    garage.preferences.favorites.add(catalog::find_model("banshee"));
    garage.preferences.recent.push_front(catalog::find_model("akane"));
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::select);
    garage.handle(Action::select);
    snapshot(1920, 1080, garage, L"spawn.png", false);
    for (int i = 0; i < 3; ++i)
        garage.handle(Action::down);
    garage.handle(Action::select);
    garage.handle(Action::down);
    snapshot(1920, 1080, garage, L"classes.png", true);
    garage.handle(Action::select);
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::pin);
    garage.prompts = Prompts::playstation;
    snapshot(1920, 1080, garage, L"cars.png", false);
    garage.result = ToolResult::spawning;
    garage.progress = 55;
    snapshot(1920, 1080, garage, L"spawning.png", true);
    garage.result = ToolResult::spawned;
    garage.spawned = garage.selected().vehicle;
    garage.prompts = Prompts::keyboard;
    snapshot(1920, 1080, garage, L"spawned.png", false);
    garage.result = ToolResult::none;
    garage.handle(Action::back);
    garage.handle(Action::back);
    garage.handle(Action::up);
    garage.handle(Action::up);
    garage.handle(Action::up);
    garage.handle(Action::select);
    snapshot(1920, 1080, garage, L"search-empty.png", false);
    for (const char letter : std::string_view("gro"))
        garage.type(letter);
    snapshot(1920, 1080, garage, L"search.png", true);
    garage.type('\b');
    garage.type('\b');
    garage.type('\b');
    garage.type('\b');
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::select);
    snapshot(1920, 1080, garage, L"recent.png", false);
    garage.handle(Action::back);
    garage.handle(Action::down);
    garage.handle(Action::down);
    garage.handle(Action::select);
    garage.handle(Action::down);
    garage.handle(Action::select);
    garage.prompts = Prompts::xbox;
    snapshot(1280, 720, garage, L"options.png", true);

    Menu finding;
    finding.handle(Action::up);
    finding.handle(Action::select);
    snapshot(1920, 1080, finding, L"menu-search-empty.png", false);
    for (const char letter : std::string_view("car"))
        finding.type(letter);
    snapshot(1920, 1080, finding, L"menu-search.png", true);
    finding.handle(Action::down);
    finding.result = ToolResult::car_replaced;
    snapshot(1920, 1080, finding, L"car-replaced.png", false);
    finding.result = ToolResult::go_there_instead;
    snapshot(1920, 1080, finding, L"car-elsewhere.png", true);
    finding.menu_search = {};
    for (const char letter : std::string_view("traffic"))
        finding.type(letter);
    snapshot(1920, 1080, finding, L"menu-search-value.png", false);

    Menu profiles;
    profiles.profiles.count = 1;
    profiles.profiles.profiles[0].rename("WWWWWWWWWWWWWWWWWWWWWWWW");
    for (int i = 0; i < 5; ++i)
        profiles.handle(Action::down);
    profiles.handle(Action::select);
    profiles.result = ToolResult::no_profile_copied;
    snapshot(1920, 1080, profiles, L"profiles.png", false);
    profiles.handle(Action::up);
    snapshot(1920, 1080, profiles, L"profiles-longest.png", true);
    profiles.handle(Action::select);
    profiles.handle(Action::up);
    profiles.handle(Action::select);
    snapshot(1920, 1080, profiles, L"profile-delete.png", false);

    Menu updating;
    update::Status status;
    status.stage = update::Stage::available;
    status.installable = true;
    status.latest = {0, 5, 0};
    std::snprintf(status.title.data(), status.title.size(), "Veyron 0.5.0");
    std::snprintf(status.version.data(), status.version.size(), "0.5.0");
    std::snprintf(status.current.data(), status.current.size(), "you have 0.4.3");
    std::snprintf(status.notes.data(), status.notes.size(), "Car lists show the game's own photo of the\xE2\x80\xA6");
    updating.set_update(status);
    updating.opened();
    snapshot(1920, 1080, updating, L"update.png", false);
    updating.handle(Action::select);
    status.stage = update::Stage::downloading;
    status.progress = 62;
    updating.set_update(status);
    snapshot(1920, 1080, updating, L"updating.png", true);
    status.stage = update::Stage::available;
    status.problem = update::Problem::failed;
    std::snprintf(status.error.data(), status.error.size(), "A file of the mod is in use or read-only");
    updating.set_update(status);
    snapshot(1920, 1080, updating, L"update-failed.png", false);
    status.problem = update::Problem::none;
    status.installable = false;
    updating.set_update(status);
    updating.result = ToolResult::none;
    snapshot(1920, 1080, updating, L"update-link.png", false);
    updating.result = ToolResult::link_copied;
    snapshot(1920, 1080, updating, L"update-copied.png", false);
    status.installable = true;
    status.stage = update::Stage::installed;
    status.progress = 100;
    updating.set_update(status);
    snapshot(1920, 1080, updating, L"update-ready.png", false);
    updating.handle(Action::select);
    for (int i = 0; i < 5; ++i)
        updating.handle(Action::down);
    updating.handle(Action::select);
    updating.prompts = Prompts::playstation;
    snapshot(1280, 720, updating, L"settings-update.png", true);
    GdiplusShutdown(token);
}
