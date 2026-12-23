#include "update/tracker.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

namespace {

using namespace veyron::update;
using gta6mods::State;

void test_versions()
{
    CHECK(parse_version("v0.4.10") > parse_version("0.4.9"));
    CHECK(parse_version("0.5.0") == (Version{0, 5, 0}));
    CHECK(!parse_version("0.5.0-beta") && !parse_version("1.2") && !parse_version("65536.0.0"));
    CHECK(!parse_version("") && !parse_version("v") && !parse_version("1..2") && !parse_version("+1.2.3"));
    char buffer[24];
    CHECK(format_version({10, 0, 7}, buffer, sizeof(buffer)) == 6 && std::string(buffer) == "10.0.7");
}

gta6mods::Status answer(State state, const char* version = "", bool installable = true)
{
    gta6mods::Status found;
    found.state = state;
    found.can_install = installable;
    std::snprintf(found.version, sizeof(found.version), "%s", version);
    std::snprintf(found.changelog, sizeof(found.changelog), "Added\n\nSearch on Home finds every option, page, weapon, "
                  "animation and car\nMore");
    return found;
}

gta6mods::Status failure(const char* error)
{
    auto found = answer(State::failed, "0.7.0");
    std::snprintf(found.error, sizeof(found.error), "%s", error);
    return found;
}

std::string last_log(Tracker& tracker)
{
    Log entry;
    while (tracker.take_log(entry)) {
    }
    return entry.text;
}

Tracker offered(const gta6mods::Status& found)
{
    Tracker tracker({"0.6.1", "1.0.2.1"});
    tracker.follow(answer(State::checking));
    CHECK(tracker.status().stage == Stage::checking);
    tracker.follow(found);
    return tracker;
}

void test_offers()
{
    auto tracker = offered(answer(State::available, "0.7.0"));
    const auto& status = tracker.status();
    CHECK(status.stage == Stage::available && status.installable && status.latest == (Version{0, 7, 0}));
    CHECK(std::string(status.title.data()) == "Veyron 0.7.0" && std::string(status.current.data()) == "you have 0.6.1");
    CHECK(std::string(status.notes.data()) == "Search on Home finds every option, page\xE2\x80\xA6");
    CHECK(last_log(tracker) == "Veyron: update 0.7.0 is available");
    const auto serial = status.serial;
    tracker.follow(answer(State::available, "0.7.0"));
    CHECK(status.serial == serial);

    auto page_only = offered(answer(State::available, "0.7.0", false));
    CHECK(page_only.status().stage == Stage::available && !page_only.status().installable);

    auto same_game = answer(State::available, "0.7.0");
    std::snprintf(same_game.game_version, sizeof(same_game.game_version), "1.0.2.1");
    CHECK(offered(same_game).status().stage == Stage::available);
    std::snprintf(same_game.game_version, sizeof(same_game.game_version), "1.0.3.0");
    CHECK(offered(same_game).status().stage == Stage::current);

    CHECK(offered(answer(State::available, "next")).status().stage == Stage::current);
    CHECK(offered(answer(State::current)).status().stage == Stage::current);
    auto offline = offered(failure("no response from gta6mods.site"));
    CHECK(offline.status().stage == Stage::current && offline.status().problem == Problem::none);
    CHECK(last_log(offline) == "Veyron: update check failed, no response from gta6mods.site");
}

void test_installing()
{
    auto tracker = offered(answer(State::available, "0.7.0"));
    const auto& status = tracker.status();
    tracker.begin(State::downloading);
    CHECK(status.stage == Stage::downloading && status.progress == 0);
    auto busy = answer(State::downloading, "0.7.0");
    busy.progress = 40;
    tracker.follow(busy);
    CHECK(status.progress == 40);
    tracker.follow(answer(State::available, "0.7.0"));
    CHECK(status.stage == Stage::available && status.problem == Problem::cancelled);

    tracker.begin(State::downloading);
    tracker.follow(failure("a file of the mod is in use or read-only, it is tried again the next time you start the game"));
    CHECK(status.stage == Stage::available && status.problem == Problem::failed);
    CHECK(std::string(status.error.data()) == "A file of the mod is in use or read-only");

    tracker.begin(State::checking);
    CHECK(status.stage == Stage::downloading && status.problem == Problem::none);
    tracker.follow(answer(State::available, "0.7.1"));
    CHECK(status.stage == Stage::available && status.problem == Problem::none && status.latest == (Version{0, 7, 1}));

    tracker.begin(State::downloading);
    tracker.follow(answer(State::ready, "0.7.1"));
    CHECK(status.stage == Stage::installed && status.progress == 100);
    CHECK(last_log(tracker) == "Veyron: installed 0.7.1, restart the game to use it");
}

}

int main()
{
    test_versions();
    test_offers();
    test_installing();
    std::puts("update tests passed");
}
