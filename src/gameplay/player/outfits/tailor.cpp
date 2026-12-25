#include "tailor.hpp"
#include "gameplay/player/player.hpp"

#include <cstdio>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr std::size_t most_logged = 12;

static void log_pieces(vise::Host host, const char* problem, const Pieces& pieces) noexcept
{
    if (!pieces.count)
        return;
    std::array<char, 200> text{};
    auto length = std::snprintf(text.data(), text.size(), "Veyron: %d %s:", pieces.count, problem);
    for (const auto piece : pieces.view().first(std::min<std::size_t>(pieces.count, most_logged)))
        length += std::snprintf(text.data() + length, text.size() - length, " %08X", piece.item);
    host.log(VISE_LOG_INFO, text.data());
}

static NativeHandle request_of(NativeInvoker game, std::uint32_t collection) noexcept
{
    auto request = game.call<NativeHandle>(MISC::_GET_APPEARANCE_OF_OUTFIT_COLLECTION, collection);
    request.hi &= 0xFFFFFFFF;
    return request;
}

ToolResult Tailor::prepare(vise::Host host, Character& character) noexcept
{
    if (busy())
        return ToolResult::still_changing;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    character = playing_as(NativeInvoker(host));
    if (character == Character::none)
        return ToolResult::story_character_only;
    return natives.resolve(host) ? ToolResult::none : ToolResult::needs_newer_vise;
}

ToolResult Tailor::measure(vise::Host host, Outfit& outfit) noexcept
{
    if (const auto result = prepare(host, outfit.character); result != ToolResult::none)
        return result;
    const auto look = read_look(NativeInvoker(host), natives, ped);
    if (!look)
        return ToolResult::clothes_unreadable;
    log_pieces(host, "saved pieces without a known tag", look->unplaced);
    outfit.clothes = look->clothes;
    return outfit.clothes.count ? ToolResult::none : ToolResult::nothing_worn;
}

ToolResult Tailor::wear(vise::Host host, const Outfit& outfit, std::uint64_t now) noexcept
{
    auto character = Character::none;
    if (const auto result = prepare(host, character); result != ToolResult::none)
        return result;
    if (outfit.character != character)
        return outfit.character == Character::jason ? ToolResult::saved_for_jason : ToolResult::saved_for_lucia;
    return change(host, outfit, false, now);
}

ToolResult Tailor::undo(vise::Host host, std::uint64_t now) noexcept
{
    auto character = Character::none;
    if (const auto result = prepare(host, character); result != ToolResult::none)
        return result;
    return previous.character == character ? change(host, previous, true, now) : ToolResult::no_undo;
}

ToolResult Tailor::change(vise::Host host, const Outfit& outfit, bool back, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    const auto look = read_look(game, natives, ped);
    if (!look)
        return ToolResult::clothes_unreadable;
    Collection fresh(game);
    Pieces refused;
    const bool packed = pack(fresh, natives, look->body, outfit.clothes, refused);
    log_pieces(host, "pieces the game refused", refused);
    if (!packed)
        return ToolResult::outfit_refused;
    blank = request_of(game, fresh.id());
    if (!game.call<bool>(natives.load, fresh.id()))
        return ToolResult::outfit_refused;

    collection = fresh.keep();
    before = {outfit.character, look->clothes};
    wanted = outfit.clothes;
    undoing = back;
    on = 0;
    phase = Phase::loading;
    deadline = now + load_timeout;
    return ToolResult::changing;
}

ToolResult Tailor::update(vise::Host host, std::uint64_t now) noexcept
{
    if (!busy())
        return ToolResult::none;
    const NativeInvoker game(host);
    NativeHandle player;
    auto result = check_player(host, player);
    if (result == ToolResult::none && player != ped)
        result = ToolResult::no_player;
    if (result != ToolResult::none) {
        Collection::release(game, collection);
        phase = Phase::idle;
        return result;
    }
    if (phase == Phase::loading)
        return load(game, now);
    return now >= deadline ? finish(host) : ToolResult::none;
}

ToolResult Tailor::load(NativeInvoker game, std::uint64_t now) noexcept
{
    const auto request = request_of(game, collection);
    const bool ready = request.valid() && request != blank &&
                       game.call<bool>(MISC::_HAS_OUTFIT_REQUEST_LOADED, request);
    if (!ready && now < deadline)
        return ToolResult::none;
    if (ready)
        game.invoke_void(INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED, ped, request, false);
    Collection::release(game, collection);
    if (!ready) {
        phase = Phase::idle;
        return ToolResult::outfit_timed_out;
    }
    previous = undoing ? Outfit{} : before;
    phase = Phase::settling;
    deadline = now + settle_time;
    return ToolResult::none;
}

ToolResult Tailor::finish(vise::Host host) noexcept
{
    phase = Phase::idle;
    const auto look = read_look(NativeInvoker(host), natives, ped);
    if (!look)
        return ToolResult::unconfirmed;
    Pieces missing;
    for (const auto piece : wanted.view()) {
        if (!look->clothes.has(piece.item))
            missing.add(piece);
    }
    log_pieces(host, "pieces didn't go on", missing);
    on = static_cast<std::uint8_t>(wanted.count - missing.count);
    if (!missing.count)
        return undoing ? ToolResult::clothes_back : ToolResult::outfit_on;
    return on ? ToolResult::some_clothes : ToolResult::outfit_refused;
}

}
