#include "record.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

struct Band {
    std::int32_t level;
    float score;
};

static constexpr std::array<Band, temper_names.size()> bands{{{7, 0.f}, {5, -26.f}, {4, -56.f}, {2, -85.f}}};

ToolResult clean_record(NativeInvoker game, NativeHandle ped) noexcept
{
    const bool record = game.invoke_void(LAW::_CLEAR_CRIME_RECORD_FOR_PED, ped, true);
    const bool crimes = game.invoke_void(LAW::_ABSOLVE_PED_CRIMES, ped, std::int32_t{0}, NativeHandle{});
    const bool witnesses = game.invoke_void(LAW::_ABSOLVE_PED_FROM_WITNESSES, ped, std::int32_t{0}, true);
    const bool recognition = game.invoke_void(LAW::_ABSOLVE_PED_RECOGNITION, ped, std::uint32_t{0}, NativeHandle{});
    return record && crimes && witnesses && recognition ? ToolResult::record_cleaned : ToolResult::unavailable;
}

static std::uint32_t story_character(NativeInvoker game) noexcept
{
    switch (game.call<std::uint32_t>(PLAYER::_GET_PLAYER_CHARACTER_HASH, std::int32_t{0})) {
    case vise::game::joaat32("player_jason"): return vise::game::joaat32("jason");
    case vise::game::joaat32("player_lucia"): return vise::game::joaat32("lucia");
    default: return 0;
    }
}

static Temper temper_of(NativeInvoker game, std::uint32_t character) noexcept
{
    const auto level = read_int(game, PLAYER::_GET_STORY_CHARACTER_TEMPERAMENT_LEVEL, character);
    for (std::size_t i = 0; level && i < bands.size(); ++i) {
        if (bands[i].level == *level)
            return static_cast<Temper>(i);
    }
    return Temper::unknown;
}

Temper read_temper(NativeInvoker game) noexcept
{
    const auto character = story_character(game);
    return character ? temper_of(game, character) : Temper::unknown;
}

ToolResult set_temper(NativeInvoker game, Temper temper) noexcept
{
    const auto character = story_character(game);
    if (!character)
        return ToolResult::story_character_only;
    if (temper >= Temper::unknown || !read_float(game, PLAYER::_GET_STORY_CHARACTER_TEMPERAMENT_VALUE, character))
        return ToolResult::unavailable;
    const auto condition = read_int(game, PLAYER::_GET_STORY_CHARACTER_TEMPERAMENT_CONDITION, character);
    if (!condition || (*condition &&
        !game.invoke_void(PLAYER::_SET_STORY_CHARACTER_TEMPERAMENT_CONDITION, character, std::int32_t{0})))
        return ToolResult::unavailable;
    if (!game.invoke_void(PLAYER::_SET_STORY_CHARACTER_TEMPERAMENT_VALUE, character,
                          bands[static_cast<std::size_t>(temper)].score))
        return ToolResult::unavailable;
    return temper_of(game, character) == temper ? ToolResult::temper_set : ToolResult::unconfirmed;
}

}
