#include "tracker.hpp"

#include <algorithm>
#include <cstring>
#include <string_view>
#include <utility>

namespace veyron::update {

namespace {

using gta6mods::State;

constexpr std::size_t line_limit = 44;

template <std::size_t Size>
void copy_text(std::array<char, Size>& target, std::string_view text) noexcept
{
    const auto length = std::min(text.size(), Size - 1);
    std::memcpy(target.data(), text.data(), length);
    target[length] = 0;
}

std::string shorten(std::string_view text)
{
    if (text.size() <= line_limit)
        return std::string(text);
    auto cut = text.rfind(' ', line_limit);
    if (cut == std::string_view::npos || cut < line_limit / 2) {
        cut = line_limit;
        while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80)
            --cut;
    }
    while (cut > 0 && (text[cut - 1] == ',' || text[cut - 1] == ' ' || text[cut - 1] == '.'))
        --cut;
    return std::string(text.substr(0, cut)) + "\xE2\x80\xA6";
}

bool heading(std::string_view line) noexcept
{
    constexpr std::string_view headings[] = {"Added", "Changed", "Deprecated", "Removed", "Fixed", "Security"};
    return std::ranges::find(headings, line) != std::end(headings);
}

std::string first_change(std::string_view changelog)
{
    while (!changelog.empty()) {
        const auto end = changelog.find('\n');
        auto line = changelog.substr(0, end);
        changelog = end == std::string_view::npos ? std::string_view{} : changelog.substr(end + 1);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.remove_suffix(1);
        if (!line.empty() && !heading(line))
            return shorten(line);
    }
    return {};
}

std::string short_reason(std::string_view error)
{
    if (error.size() > line_limit)
        error = error.substr(0, error.find(','));
    auto text = shorten(error);
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

}

Tracker::Tracker(Host host) : host(std::move(host))
{
}

void Tracker::begin(State wanted)
{
    state = wanted;
    progress = 0;
    show(Stage::downloading);
}

void Tracker::follow(const gta6mods::Status& found)
{
    if (found.state == state && found.progress == progress)
        return;
    const auto before = std::exchange(state, found.state);
    progress = found.progress;
    switch (found.state) {
    case State::idle:
        break;
    case State::checking:
        show(shown.known() ? Stage::downloading : Stage::checking);
        break;
    case State::current:
        show(Stage::current);
        log(false, "up to date (" + host.version + ")");
        break;
    case State::available:
        if (before == State::downloading) {
            show(Stage::available, Problem::cancelled);
            log(false, "update download cancelled");
        } else {
            offer(found);
        }
        break;
    case State::downloading:
        show(Stage::downloading, Problem::none, found.progress);
        break;
    case State::ready:
        describe(found);
        show(Stage::installed, Problem::none, 100);
        log(false, std::string("installed ") + found.version + ", restart the game to use it");
        break;
    case State::failed:
        fail(found);
        break;
    }
}

bool Tracker::take_log(Log& entry)
{
    if (logs.empty())
        return false;
    entry = std::move(logs.front());
    logs.pop_front();
    return true;
}

void Tracker::offer(const gta6mods::Status& found)
{
    const std::string version = found.version;
    if (!parse_version(version)) {
        show(Stage::current);
        log(true, "an update was ignored, its version could not be read");
        return;
    }
    if (found.game_version[0] && host.game_build != found.game_version) {
        show(Stage::current);
        log(false, version + " is for another game build, not offered");
        return;
    }
    describe(found);
    show(Stage::available);
    log(false, "update " + version + (shown.installable ? " is available" : " is available on the mod page only"));
}

void Tracker::fail(const gta6mods::Status& found)
{
    if (!shown.known()) {
        show(Stage::current);
        log(true, std::string("update check failed, ") + found.error);
        return;
    }
    copy_text(shown.error, short_reason(found.error));
    show(Stage::available, Problem::failed);
    log(true, std::string("update ") + shown.version.data() + " was not installed, " + found.error);
}

void Tracker::describe(const gta6mods::Status& found)
{
    shown.latest = parse_version(found.version).value_or(Version{});
    shown.installable = found.can_install != 0;
    copy_text(shown.title, std::string("Veyron ") + found.version);
    copy_text(shown.version, found.version);
    copy_text(shown.current, "you have " + host.version);
    copy_text(shown.notes, first_change(found.changelog));
}

void Tracker::show(Stage stage, Problem problem, int percent)
{
    shown.stage = stage;
    shown.problem = problem;
    shown.progress = static_cast<std::uint8_t>(std::clamp(percent, 0, 100));
    ++shown.serial;
}

void Tracker::log(bool warning, const std::string& text)
{
    logs.push_back({warning, "Veyron: " + text});
}

}
