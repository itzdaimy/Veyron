#pragma once

#include <vise_game.hpp>
#include <vise_story.hpp>

#include <bit>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <set>

namespace test {

struct World {
    vise::NativeHandle player{42, 0x1234}, vehicle{79, 0x5678}, former{};
    bool mission = false;
    bool alive = true;
    bool in_vehicle = false;
    bool exists = true;
    bool apply = true;
    int wanted = 3;
    int hour = 7;
    int minute = 15;
    int repairs = 0, tyres = 0, health = 0, clears = 0, changes = 0, calls = 0;
    std::set<std::uint64_t> invincible, stamina, frozen, burst_proof, strong, dent_proof, rigid, shielded;
    bool player_god = false;
    int max_wanted = 5;
    bool upside_down = false;
    float speed = 0;
    int flips = 0;
    bool switching = false;
    bool waypoint = false;
    vise::Vec3 waypoint_at{};
    std::optional<float> ground;
    std::optional<float> water;
    bool scene_loaded = false;
    bool scene_active = false;
    bool focused = false;
    bool collision = true;
    vise::Vec3 position{10, 20, 30};
    float heading = 1.5f;
    int moves = 0;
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
        const auto real = [](float value) { return static_cast<std::uint64_t>(std::bit_cast<unsigned>(value)); };
        const auto vector = [&](vise::Vec3 value) {
            call.return_count = 2;
            call.returns[0] = real(value.x) | real(value.y) << 32;
            call.returns[1] = real(value.z);
            return VISE_OK;
        };
        const auto decode = [&](int index) {
            return vise::Vec3{std::bit_cast<float>(static_cast<unsigned>(args[index])),
                              std::bit_cast<float>(static_cast<unsigned>(args[index] >> 32)),
                              std::bit_cast<float>(static_cast<unsigned>(args[index + 1]))};
        };
        const auto mark = [&](std::set<std::uint64_t>& flags, bool on) {
            if (on)
                flags.insert(entity.lo);
            else
                flags.erase(entity.lo);
        };
        const bool known = entity == player || entity == vehicle || (former.valid() && entity == former);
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
            require(count == 2 && entity.valid() && known, hash);
            return number(entity == player || entity == former || exists);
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
        case VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH:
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
        case ENTITY::SET_ENTITY_INVINCIBLE:
            require(count == 3 && known, hash);
            mark(invincible, args[2] != 0);
            return VISE_OK;
        case PLAYER::SET_PLAYER_INVINCIBLE:
            require(count == 2 && !args[0], hash);
            player_god = args[1] != 0;
            return VISE_OK;
        case PED::SET_PED_CONFIG_FLAG:
            require(count == 4 && known && entity != vehicle && args[2] == 540, hash);
            mark(stamina, args[3] != 0);
            return VISE_OK;
        case PLAYER::GET_MAX_WANTED_LEVEL:
            require(!count, hash);
            return number(max_wanted);
        case PLAYER::SET_MAX_WANTED_LEVEL:
            require(count == 1 && args[0] <= 6, hash);
            max_wanted = static_cast<int>(args[0]);
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_TYRES_CAN_BURST:
            require(count == 3 && entity == vehicle, hash);
            mark(burst_proof, !args[2]);
            return VISE_OK;
        case ENTITY::GET_ENTITY_ROTATION:
            require(count == 3 && entity == vehicle && args[2] == 2, hash);
            return vector({0.1f, upside_down ? 3.1f : -0.2f, 1.f});
        case ENTITY::GET_ENTITY_CAN_BE_DAMAGED:
            require(count == 2 && entity == vehicle, hash);
            return number(!invincible.contains(entity.lo));
        case VEHICLE::SET_VEHICLE_STRONG:
            require(count == 3 && entity == vehicle, hash);
            mark(strong, args[2] != 0);
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED:
            require(count == 3 && entity == vehicle, hash);
            mark(dent_proof, !args[2]);
            return VISE_OK;
        case VEHICLE::_SET_VEHICLE_DEFORMATION_DISABLED:
            require(count == 3 && entity == vehicle, hash);
            mark(rigid, args[2] != 0);
            return VISE_OK;
        case VEHICLE::_SHIELD_VEHICLE_PROOFS:
            require(count == 3 && entity == vehicle, hash);
            mark(shielded, !args[2]);
            return VISE_OK;
        case ENTITY::GET_ENTITY_SPEED:
            require(count == 2 && known, hash);
            return number(real(speed));
        case VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY:
            require(count == 5 && entity == vehicle && !args[2] && !args[3] && !args[4], hash);
            ++flips;
            upside_down = false;
            return number(1);
        case STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS:
            require(!count, hash);
            return number(switching);
        case MAP::IS_WAYPOINT_ACTIVE:
            require(!count, hash);
            return number(waypoint);
        case MAP::_GET_WAYPOINT_COORDS:
            require(!count && waypoint, hash);
            return vector(waypoint_at);
        case ENTITY::GET_ENTITY_COORDS:
            require(count == 3 && known && args[2] == 1, hash);
            return vector(position);
        case ENTITY::GET_ENTITY_HEADING:
            require(count == 2 && known, hash);
            return number(real(heading));
        case ENTITY::FREEZE_ENTITY_POSITION:
            require(count == 3 && known, hash);
            mark(frozen, args[2] != 0);
            return VISE_OK;
        case STREAMING::SET_FOCUS_POS_AND_VEL:
            require(count == 4, hash);
            focused = true;
            return VISE_OK;
        case STREAMING::CLEAR_FOCUS:
            require(!count, hash);
            focused = false;
            return VISE_OK;
        case STREAMING::REQUEST_COLLISION_AT_COORD:
            require(count == 2, hash);
            return VISE_OK;
        case STREAMING::LOAD_SCENE_START_SPHERE:
            require(count == 4 && std::bit_cast<float>(static_cast<unsigned>(args[2])) > 0, hash);
            scene_active = true;
            return number(1);
        case STREAMING::IS_LOAD_SCENE_LOADED:
            require(!count, hash);
            return number(scene_loaded);
        case STREAMING::LOAD_SCENE_STOP:
            require(!count, hash);
            scene_active = false;
            return VISE_OK;
        case MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD:
            require(count == 4 && args[2] && decode(0).z == 1000.f, hash);
            if (ground)
                *reinterpret_cast<float*>(args[2]) = *ground;
            return number(ground.has_value());
        case WATER::GET_WATER_HEIGHT_NO_WAVES:
            require(count == 3 && args[2], hash);
            if (water)
                *reinterpret_cast<float*>(args[2]) = *water;
            return number(water.has_value());
        case ENTITY::_SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET:
            require(count == 8 && known && frozen.contains(entity.lo), hash);
            position = decode(2);
            heading = std::bit_cast<float>(static_cast<unsigned>(args[4]));
            ++moves;
            return VISE_OK;
        case ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY:
            require(count == 2 && known, hash);
            return number(collision);
        default:
            require(false, hash);
            return VISE_ERR_UNAVAILABLE;
        }
    }
};

}
