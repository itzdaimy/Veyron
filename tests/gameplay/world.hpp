#pragma once

#include <vise_game.hpp>
#include <vise_story.hpp>

#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <map>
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
    int repairs = 0, tyres = 0, health = 0, clears = 0, changes = 0, calls = 0, washes = 0;
    std::set<std::uint64_t> invincible, stamina, frozen, burst_proof, strong, dent_proof, rigid, shielded;
    std::set<std::uint64_t> faded, steady, unseen, unnoticed, fast_legs;
    int stances = 0;
    int max_wanted = 5;
    int player_health = 60;
    float armor[6]{};
    float armor_limit = 80;
    bool focus_unlocked = true;
    float focus = 20;
    float breath = 30;
    vise::Vec3 velocity{}, push{}, forward{0, 1, 0};
    bool airborne = false, jumping = false, sprinting = false;
    int pushes = 0, boosts = 0, recoveries = 0, blocks = 0;
    std::uint64_t add_cash = 0xCA5400000001ULL, bank_credit = 0xCA5400000002ULL, bank_debit = 0xCA5400000003ULL;
    std::int64_t wallet = 250, bank = 5'000, stash = 0;
    bool bank_busy = false;
    std::set<std::uint64_t> endless, full_clips;
    std::map<std::uint64_t, float> damage;
    int damage_types = 0;
    bool explosive_ammo = false, fire_ammo = false, refillable = true;
    bool clock_paused = false, weather_frozen = false;
    std::uint32_t weather = 0;
    int fades = 0;
    float wind = -1, game_speed = 1;
    float traffic = 1, road_traffic = 1, traffic_cap = 1;
    float people = 1, standing_people = 1, walking_people = 1;
    int densities = 0;
    bool upside_down = false;
    float speed = 0;
    float vehicle_health = 0.4f;
    float vehicle_deformation = 0;
    int broken_vehicle_parts = 0;
    bool vehicle_collided = false;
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
    std::uint64_t create_native = 0x5EED5EED5EED5EEDULL;
    int load_polls = 0;
    int busy_polls = 0;
    std::int32_t create_result = 1;
    int find_polls = 0;
    bool created = false;
    bool warp_takes = true;
    int creates = 0;
    vise::NativeHandle spawned{91, 0x9100};
    vise::NativeHandle parked{};
    vise::NativeHandle seat{};
    std::uint32_t tracker = 0x3A402C7E;
    std::uint64_t requested = 0;
    std::uint64_t released = 0;
    vise::Vec3 created_at{};
    float created_heading = 0;
    std::set<std::uint64_t> cars, missions, deleted, unlocked, keyless, engines;

    static void require(bool valid, std::uint64_t hash)
    {
        if (!valid) {
            std::fprintf(stderr, "Unexpected native or arguments for %llx\n", hash);
            std::exit(1);
        }
    }

    vise_status_t resolve(std::string_view name, std::uint64_t& hash) const
    {
        for (const auto& [known, value] : {std::pair{"VISE::_CREATE_VEHICLE", create_native},
                                           std::pair{"VISE::_ADD_CASH", add_cash},
                                           std::pair{"VISE::_BANK_CREDIT", bank_credit},
                                           std::pair{"VISE::_BANK_DEBIT", bank_debit}}) {
            if (name == known) {
                hash = value;
                return VISE_OK;
            }
        }
        return VISE_ERR_NOT_FOUND;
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
        const bool known = entity == player || entity == vehicle || (former.valid() && entity == former) ||
                           cars.contains(entity.lo) || (parked.valid() && entity == parked);
        if (hash == create_native) {
            require(count == 4 && args[0] == requested, hash);
            ++creates;
            if (busy_polls > 0) {
                --busy_polls;
                return number(0);
            }
            created_at = decode(1);
            created_heading = std::bit_cast<float>(static_cast<unsigned>(args[3]));
            if (create_result == 1) {
                created = true;
                cars.insert(spawned.lo);
            }
            return number(static_cast<std::uint32_t>(create_result));
        }
        if (hash == add_cash) {
            require(count == 2, hash);
            auto& held = args[0] == 0x96F2DE61 ? wallet : args[0] == 0x545AA73A ? bank : stash;
            const auto change = static_cast<std::int64_t>(args[1]);
            require(args[0] != 0x545AA73A || !change, hash);
            held += change;
            return number(static_cast<std::uint64_t>(held));
        }
        if (hash == bank_credit || hash == bank_debit) {
            require(count == 1 && static_cast<std::int64_t>(args[0]) > 0, hash);
            if (bank_busy)
                return number(static_cast<std::uint64_t>(-1));
            const auto change = static_cast<std::int64_t>(args[0]);
            bank += hash == bank_credit ? change : -change;
            return number(args[0]);
        }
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
            if (cars.contains(entity.lo))
                return number(!deleted.contains(entity.lo));
            return number(entity == player || entity == former || exists);
        case ENTITY::IS_ENTITY_DEAD:
            require(count == 2 && (entity == player || entity == vehicle), hash);
            return number(!alive);
        case PED::GET_VEHICLE_PED_IS_USING:
            require(count == 3 && entity == player && args[2] == 0, hash);
            return handle(seat.valid() ? seat : in_vehicle ? vehicle : vise::NativeHandle{});
        case VEHICLE::SET_VEHICLE_FIXED:
            require(count == 2 && entity == vehicle && in_vehicle && exists, hash);
            ++repairs;
            if (apply) {
                vehicle_deformation = 0;
                broken_vehicle_parts = 0;
                strong.erase(entity.lo);
            }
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
            if (apply)
                vehicle_health = 1.f;
            return VISE_OK;
        case VEHICLE::GET_VEHICLE_ENGINE_HEALTH:
        case VEHICLE::GET_VEHICLE_BODY_HEALTH:
        case VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH:
            require(count == 2 && entity == vehicle, hash);
            return number(real(apply ? vehicle_health : 0.4f));
        case VEHICLE::_GET_VEHICLE_PERMANENT_DEFORMATION:
            require(count == 2 && entity == vehicle, hash);
            return number(real(vehicle_deformation));
        case VEHICLE::GET_VEHICLE_NUM_OF_BROKEN_OFF_PARTS:
            require(count == 2 && entity == vehicle, hash);
            return number(broken_vehicle_parts);
        case ENTITY::HAS_ENTITY_COLLIDED_WITH_ANYTHING:
            require(count == 2 && entity == vehicle, hash);
            return number(vehicle_collided);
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
            require(count == 2 && !args[0] && !args[1], hash);
            return VISE_OK;
        case PED::SET_PED_USING_ACTION_MODE:
            require(count == 4 && known && !args[2] && static_cast<std::int32_t>(args[3]) == -1, hash);
            ++stances;
            return VISE_OK;
        case ENTITY::SET_ENTITY_ALPHA:
            require(count == 4 && known && !args[2] && !args[3], hash);
            mark(faded, true);
            return VISE_OK;
        case ENTITY::RESET_ENTITY_ALPHA:
            require(count == 2 && known, hash);
            mark(faded, false);
            return VISE_OK;
        case PED::SET_PED_CAN_RAGDOLL:
        case PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT:
            require(count == 3 && known, hash);
            mark(steady, !args[2]);
            return VISE_OK;
        case PED::SET_RAGDOLL_BLOCKING_FLAGS:
            require(count == 3 && known && args[2] == 0x3EFFF, hash);
            ++blocks;
            return VISE_OK;
        case PED::CLEAR_RAGDOLL_BLOCKING_FLAGS:
            require(count == 3 && known && args[2] == 0x3EFFF, hash);
            return VISE_OK;
        case PLAYER::SET_POLICE_IGNORE_PLAYER:
            require(count == 3 && known, hash);
            mark(unseen, args[2] != 0);
            return VISE_OK;
        case PLAYER::SET_EVERYONE_IGNORE_PLAYER:
            require(count == 3 && known, hash);
            mark(unnoticed, args[2] != 0);
            return VISE_OK;
        case PLAYER::IS_SPECIAL_ABILITY_ENABLED:
            require(count == 3 && entity == player && !args[2], hash);
            return number(focus_unlocked);
        case PLAYER::_GET_PLAYER_SPECIAL_ABILITY_METER:
            require(count == 3 && entity == player && !args[2], hash);
            return number(real(focus));
        case PLAYER::_CHANGE_PED_SPECIAL_ABILITY_METER:
            require(count == 6 && entity == player && !args[2] && args[4] == 1 && !args[5], hash);
            focus = std::bit_cast<float>(static_cast<unsigned>(args[3]));
            return VISE_OK;
        case PLAYER::_PLAYER_SET_BREATH_PERCENT_REMAINING:
            require(count == 2 && !args[0], hash);
            breath = std::bit_cast<float>(static_cast<unsigned>(args[1]));
            return VISE_OK;
        case PED::IS_PED_ON_FOOT:
            require(count == 2 && entity == player, hash);
            return number(!in_vehicle);
        case ENTITY::IS_ENTITY_IN_AIR:
            require(count == 2 && entity == player, hash);
            return number(airborne);
        case PED::IS_PED_JUMPING:
            require(count == 2 && entity == player, hash);
            return number(jumping);
        case TASK::IS_PED_SPRINTING:
            require(count == 2 && entity == player, hash);
            return number(sprinting);
        case TASK::IS_PED_RUNNING:
        case TASK::IS_PED_WALKING:
        case TASK::IS_PED_GETTING_UP:
        case PED::IS_PED_FALLING:
        case PED::IS_PED_RAGDOLL:
        case PED::IS_PED_SWIMMING:
        case PED::IS_PED_CLIMBING:
        case PED::IS_PED_VAULTING:
        case PED::IS_PED_DIVING:
        case ENTITY::IS_ENTITY_IN_WATER:
            require(count == 2 && entity == player, hash);
            return number(0);
        case ENTITY::GET_ENTITY_FORWARD_VECTOR:
            require(count == 2 && entity == player, hash);
            return vector(forward);
        case ENTITY::APPLY_FORCE_TO_ENTITY:
            require(count == 13 && entity == player && args[2] == 1 && !args[7] && args[9] && args[10] && !args[11] &&
                    args[12], hash);
            push = decode(3);
            ++pushes;
            return VISE_OK;
        case TASK::CLEAR_PED_TASKS_IMMEDIATELY:
            require(count == 4 && entity == player && !args[2] && !args[3], hash);
            ++recoveries;
            return VISE_OK;
        case PED::SET_PED_MOVE_RATE_OVERRIDE:
            require(count == 3 && known && std::bit_cast<float>(static_cast<unsigned>(args[2])) <= 1.15f, hash);
            mark(fast_legs, true);
            return VISE_OK;
        case PED::_CLEAR_PED_MOVE_RATE_OVERRIDE:
            require(count == 2 && known, hash);
            mark(fast_legs, false);
            return VISE_OK;
        case ENTITY::GET_ENTITY_SPEED_VECTOR:
            require(count == 3 && entity == player && !args[2], hash);
            return vector(velocity);
        case ENTITY::SET_ENTITY_VELOCITY:
            require(count == 4 && entity == player, hash);
            velocity = decode(2);
            ++boosts;
            return VISE_OK;
        case PED::GET_PED_MAX_HEALTH:
            require(count == 2 && entity == player, hash);
            return number(200);
        case ENTITY::SET_ENTITY_HEALTH:
            require(count == 7 && entity == player && !args[3] && !args[4] && !args[5] && !args[6], hash);
            player_health = static_cast<int>(args[2]);
            return VISE_OK;
        case PED::_GET_PED_MAX_ARMOUR_ON_BODY_PART:
            require(count == 3 && entity == player && args[2] < 6, hash);
            return number(real(armor_limit));
        case PED::_FORCE_SET_PED_ARMOUR_ON_BODY_PART:
            require(count == 5 && entity == player && args[3] < 6 && !args[4], hash);
            armor[args[3]] = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case PLAYER::SET_PLAYER_WANTED_LEVEL:
            require(count == 3 && entity == player && args[2] >= 1 && args[2] <= 6, hash);
            if (apply)
                wanted = std::min(static_cast<int>(args[2]), max_wanted);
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
        case STREAMING::REQUEST_MODEL:
            require(count == 1 && args[0], hash);
            requested = args[0];
            return VISE_OK;
        case STREAMING::HAS_MODEL_LOADED:
            require(count == 1 && args[0] == requested, hash);
            if (load_polls > 0) {
                --load_polls;
                return number(0);
            }
            return number(1);
        case STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED:
            require(count == 1 && args[0], hash);
            released = args[0];
            return VISE_OK;
        case VEHICLE::GET_CLOSEST_VEHICLE:
            require(count == 5 && args[3] == requested && args[4] == 71 &&
                    std::bit_cast<float>(static_cast<unsigned>(args[2])) > 0, hash);
            if (created && find_polls-- <= 0)
                return handle(spawned);
            return handle(parked);
        case ENTITY::SET_ENTITY_AS_MISSION_ENTITY:
            require(count == 4 && known && args[2] && args[3], hash);
            missions.insert(entity.lo);
            return VISE_OK;
        case VEHICLE::_GET_CURRENT_MOD_ITEM_IN_SLOT_ON_VEHICLE:
            require(count == 3 && cars.contains(entity.lo) && args[2] == 0x8C570222, hash);
            return number(tracker);
        case VEHICLE::_REMOVE_MOD_ITEM_FROM_VEHICLE:
            require(count == 3 && cars.contains(entity.lo) && args[2] == tracker && tracker, hash);
            tracker = 0;
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_DOORS_LOCKED:
            require(count == 3 && cars.contains(entity.lo) && args[2] == 1, hash);
            unlocked.insert(entity.lo);
            return VISE_OK;
        case VEHICLE::_SET_VEHICLE_NEEDS_KEYS:
        case VEHICLE::_SET_VEHICLE_NEVER_UNLOCKS:
            require(count == 3 && cars.contains(entity.lo) && !args[2], hash);
            keyless.insert(entity.lo);
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_ENGINE_ON:
            require(count == 5 && cars.contains(entity.lo) && args[2], hash);
            engines.insert(entity.lo);
            return VISE_OK;
        case TASK::TASK_WARP_PED_INTO_VEHICLE:
            require(count == 5 && entity == player && cars.contains(args[2]) && static_cast<std::int32_t>(args[4]) == -1,
                    hash);
            if (warp_takes)
                seat = {args[2], args[3]};
            return VISE_OK;
        case ENTITY::_DELETE_ENTITY_DEFERRED:
            require(count == 2 && cars.contains(entity.lo), hash);
            deleted.insert(entity.lo);
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_DIRT_LEVEL:
            require(count == 3 && entity == vehicle && args[2] == 0, hash);
            ++washes;
            return VISE_OK;
        case WEAPON::_SET_PED_INFINITE_AMMO_ALL:
            require(count == 3 && known, hash);
            mark(endless, args[2] != 0);
            return VISE_OK;
        case WEAPON::_SET_PED_INFINITE_AMMO_CLIP:
            require(count == 3 && known, hash);
            mark(full_clips, args[2] != 0);
            return VISE_OK;
        case WEAPON::_REFILL_AMMO_IN_CURRENT_PED_WEAPON:
            require(count == 2 && entity == player, hash);
            return number(refillable);
        case PED::_SET_DAMAGE_MODIFIER_FOR_DAMAGE_TYPE:
            require(count == 4 && known && args[2] < 19, hash);
            damage[entity.lo] = std::bit_cast<float>(static_cast<unsigned>(args[3]));
            damage_types = std::max(damage_types, static_cast<int>(args[2]) + 1);
            return VISE_OK;
        case PLAYER::_SET_EXPLOSIVE_AMMO_CHEAT:
            require(count == 2 && !args[0], hash);
            explosive_ammo = args[1] != 0;
            return VISE_OK;
        case PLAYER::_SET_FORCE_PLAYER_CHEAT_FLAG:
            require(count == 2 && !args[0], hash);
            fire_ammo = args[1] != 0;
            return VISE_OK;
        case CLOCK::PAUSE_CLOCK:
            require(count == 1, hash);
            clock_paused = args[0] != 0;
            return VISE_OK;
        case MISC::_SET_WEATHER_TYPE_FROZEN:
            require(count == 1, hash);
            weather_frozen = args[0] != 0;
            return VISE_OK;
        case MISC::_GET_WEATHER_TYPE_FROZEN:
            require(!count, hash);
            return number(weather_frozen);
        case MISC::SET_WEATHER_TYPE:
            require(count == 7 && args[0] && !args[1] && !args[2] && args[3] && !weather_frozen, hash);
            ++fades;
            if (apply)
                weather = static_cast<std::uint32_t>(args[0]);
            return VISE_OK;
        case MISC::SET_CURR_WEATHER_STATE:
            require(count == 4 && args[0] == args[1] && !args[2] && args[3], hash);
            if (apply)
                weather = static_cast<std::uint32_t>(args[0]);
            return VISE_OK;
        case MISC::GET_CURR_WEATHER_STATE:
            require(count == 3 && args[0] && args[1] && args[2], hash);
            *reinterpret_cast<std::uint32_t*>(args[1]) = weather;
            return VISE_OK;
        case MISC::SET_WIND_SPEED:
            require(count == 1, hash);
            wind = std::bit_cast<float>(static_cast<unsigned>(args[0]));
            return VISE_OK;
        case MISC::SET_TIME_SCALE:
            require(count == 1, hash);
            game_speed = std::bit_cast<float>(static_cast<unsigned>(args[0]));
            return VISE_OK;
        case MISC::_GET_SCRIPT_TIME_SCALE:
            require(!count, hash);
            return number(real(game_speed));
        case VEHICLE::_SET_VEHICLE_DENSITY_MULTIPLIER_CAP:
            require(count == 1, hash);
            traffic_cap = std::bit_cast<float>(static_cast<unsigned>(args[0]));
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME:
        case VEHICLE::_SET_VEHICLE_DENSITY_MULTIPLIER_ON_ROADS_THIS_FRAME:
        case PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME:
        case PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME:
        case PED::_SET_WANDERING_PED_DENSITY_MULTIPLIER_THIS_FRAME: {
            require(count == 1, hash);
            auto& density = hash == VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME ? traffic
                : hash == VEHICLE::_SET_VEHICLE_DENSITY_MULTIPLIER_ON_ROADS_THIS_FRAME ? road_traffic
                : hash == PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME ? people
                : hash == PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME ? standing_people : walking_people;
            density = std::bit_cast<float>(static_cast<unsigned>(args[0]));
            ++densities;
            return VISE_OK;
        }
        default:
            require(false, hash);
            return VISE_ERR_UNAVAILABLE;
        }
    }
};

}
