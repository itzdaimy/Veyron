#include "character.hpp"

namespace veyron {

Character playing_as(vise::game::NativeInvoker game) noexcept
{
    switch (game.call<std::uint32_t>(vise::natives::PLAYER::_GET_PLAYER_CHARACTER_HASH, std::int32_t{0})) {
    case vise::game::joaat32("player_jason"): return Character::jason;
    case vise::game::joaat32("player_lucia"): return Character::lucia;
    default: return Character::none;
    }
}

}
