#include "speed.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

using namespace vise::natives;

static constexpr std::uint64_t paused_after = 250;
static constexpr float smoothing = 120.f;
static constexpr float fastest = 500.f;

std::optional<float> SpeedReader::read(vise::Host host, std::uint64_t now) noexcept
{
    const vise::game::NativeInvoker game(host);
    const auto ped = vise::game::Player::local(game).ped_handle();
    if (!available(game, ped)) {
        reset();
        return std::nullopt;
    }
    const auto current = game.try_call<vise::NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!current || !current->valid()) {
        reset();
        return std::nullopt;
    }
    const auto speed = read_float(game, ENTITY::GET_ENTITY_SPEED, *current);
    if (!speed || *speed < 0 || *speed > fastest)
        return std::nullopt;

    if (*current != car) {
        reset();
        car = *current;
        shown = *speed;
        last = moved_at = now;
    }
    const auto time = read_int(game, MISC::GET_GAME_TIMER).value_or(game_time);
    if (time != game_time) {
        game_time = time;
        moved_at = now;
    }
    shown += (*speed - shown) * (1.f - std::exp(-static_cast<float>(now - last) / smoothing));
    last = now;
    return now - moved_at < paused_after ? std::optional{shown} : std::nullopt;
}

}
