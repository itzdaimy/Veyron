#pragma once

#include <vise_game.hpp>
#include <vise_story.hpp>

#include <bit>
#include <cstdio>
#include <cstdlib>

namespace test {

struct World {
    vise::NativeHandle player{42, 0x1234}, vehicle{79, 0x5678};
    bool mission = false;
    bool alive = true;
    bool in_vehicle = false;
    bool exists = true;
    bool apply = true;
    int wanted = 3;
    int hour = 7;
    int minute = 15;
    int repairs = 0, tyres = 0, health = 0, clears = 0, changes = 0, calls = 0;
    std::uint64_t failure = 0;
    std::uint64_t empty = 0;

    static void require(bool valid, std::uint64_t hash)
    {
        if (!valid) {
            std::fprintf(stderr, "Unexpected native or arguments for %llx\n", hash);
            std::exit(1);
        }
    }

    vise_status_t invoke(std::uint64_t hash, vise_native_ctx_v1& call)
    {
        using namespace vise::natives;
        ++calls;
        if (hash == failure)
            return VISE_ERR_UNAVAILABLE;
        if (hash == empty) {
            call.return_count = 0;
            return VISE_OK;
        }
        const auto& args = call.args;
        const auto count = call.arg_count;
        const vise::NativeHandle entity{args[0], args[1]};
        const auto number = [&](std::uint64_t value) {
            call.return_count = 1;
            call.returns[0] = value;
            return VISE_OK;
        };
        const auto handle = [&](vise::NativeHandle value) {
            call.return_count = 2;
            call.returns[0] = value.lo;
            call.returns[1] = value.hi;
            return VISE_OK;
        };
        switch (hash) {
        case vise::story::mission_active_hash:
            require(!count, hash);
            return number(mission);
        case PLAYER::GET_PLAYER_PED:
            require(count == 1 && args[0] == 0, hash);
            return handle(player);
        case PLAYER::PLAYER_PED_ID:
            require(!count, hash);
            return handle(player);
        case ENTITY::DOES_ENTITY_EXIST:
            require(count == 2 && entity.valid() && (entity == player || entity == vehicle), hash);
            return number(entity == player || exists);
        case ENTITY::IS_ENTITY_DEAD:
            require(count == 2 && (entity == player || entity == vehicle), hash);
            return number(!alive);
        case PED::GET_VEHICLE_PED_IS_USING:
            require(count == 3 && entity == player && args[2] == 0, hash);
            return handle(in_vehicle ? vehicle : vise::NativeHandle{});
        case VEHICLE::SET_VEHICLE_FIXED:
            require(count == 2 && entity == vehicle && in_vehicle && exists, hash);
            ++repairs;
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_TYRE_FIXED:
            require(count == 3 && entity == vehicle && args[2] < 8, hash);
            tyres |= 1 << args[2];
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_ENGINE_HEALTH:
        case VEHICLE::SET_VEHICLE_BODY_HEALTH:
        case VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH:
            require(count == 3 && entity == vehicle && args[2] == std::bit_cast<unsigned>(1.f), hash);
            ++health;
            return VISE_OK;
        case VEHICLE::GET_VEHICLE_ENGINE_HEALTH:
        case VEHICLE::GET_VEHICLE_BODY_HEALTH:
            require(count == 2 && entity == vehicle, hash);
            return number(std::bit_cast<unsigned>(apply && repairs ? 1.f : 0.4f));
        case PLAYER::GET_PLAYER_WANTED_LEVEL:
            require(count == 2 && entity == player, hash);
            return number(wanted);
        case PLAYER::CLEAR_PLAYER_WANTED_LEVEL:
            require(count == 2 && entity == player && wanted > 0, hash);
            ++clears;
            if (apply)
                wanted = 0;
            return VISE_OK;
        case CLOCK::SET_CLOCK_TIME:
            require(count == 4 && args[0] < 24 && !args[1] && !args[2] && !args[3], hash);
            ++changes;
            if (apply) {
                hour = static_cast<int>(args[0]);
                minute = 0;
            }
            return VISE_OK;
        case CLOCK::GET_CLOCK_HOURS:
            require(!count, hash);
            return number(hour);
        case CLOCK::GET_CLOCK_MINUTES:
            require(!count, hash);
            return number(minute);
        default:
            require(false, hash);
            return VISE_ERR_UNAVAILABLE;
        }
    }
};

}
