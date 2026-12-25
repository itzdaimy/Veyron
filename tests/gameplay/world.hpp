#pragma once

#include "gameplay/weapons/catalog/weapons.hpp"

#include <vise_game.hpp>
#include <vise_story.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <vector>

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
    std::set<std::uint64_t> passable;
    std::set<std::uint64_t> invincible, stamina, frozen, burst_proof, strong, dent_proof, rigid, shielded;
    std::set<std::uint64_t> faded, steady, unseen, unnoticed, fast_legs;
    int stances = 0;
    struct Shot { vise::Vec3 at{}, rotation{}; float fov = 0; bool active = false; };
    std::map<std::int32_t, Shot> cameras;
    int cameras_made = 0;
    bool filming = false, camera_draws = true;
    std::uint32_t refused_camera = 0;
    vise::Vec3 game_camera{8, 18, 32}, game_view{-0.2f, 0, 0.5f};
    float mouse_x = 0, mouse_y = 0;
    vise::Vec3 car_velocity{};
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
    std::uint64_t give_item = 0x617E17E401ULL;
    std::vector<std::uint32_t> carried;
    std::set<std::uint32_t> refused;
    std::map<std::uint32_t, int> ammo;
    std::uint32_t in_hand = 0;
    int gives = 0, swaps = 0;
    float power = 1, top_speed = 0;
    bool drifting = false;
    float lowest_fuel = 0, nitrous = 0, tank = 0;
    std::uint32_t boost_part = 0;
    bool parts_fit = true;
    std::map<std::uint32_t, std::uint32_t> part_slots, on_car;
    std::map<std::uint32_t, std::array<int, 3>> paints;
    std::set<std::uint32_t> refused_parts;
    int part_calls = 0;
    int headlights = 0;
    bool full_beam = false, left_indicator = false, right_indicator = false, siren = false, muted_siren = false;
    std::set<std::uint32_t> light_groups;
    int hazard_calls = 0;
    float dirt = 0.42f;
    int plates = 0;
    int plate_type = 0;
    std::uint32_t scenario = 0;
    std::uint64_t model = 0x4892BE1F9E76DE37ULL;
    bool passenger = false;
    vise::NativeHandle driver{}, last{};
    std::optional<vise::Vec3> road;
    enum class Task { none, route, road } task = Task::none;
    std::uint32_t driving_flags = 0;
    float cruise = 0;
    int tasks = 0;
    bool traffic_ahead = false;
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
    std::optional<float> ground, roof;
    int game_time = 0;
    std::uint32_t character = 0x072B3FF4;
    std::uint64_t load_outfit = 0xCA5400000005ULL, outfit_item = 0xCA5400000006ULL;
    std::map<std::uint32_t, std::uint32_t> worn, tags;
    std::map<std::uint32_t, std::map<std::uint32_t, std::uint32_t>> collections;
    std::set<std::uint32_t> unknown_clothes, slipping_clothes;
    std::uint32_t loading_outfit = 0, next_collection = 0x10001;
    int outfit_polls = 0, dressings = 0;
    float temper_score = -60;
    int temper_condition = 0;
    int cleaned = 0;
    int cleared_points = 0;
    bool fog_updated = false;
    std::set<std::uint64_t> unpunished, unreported;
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
                                           std::pair{"VISE::_BANK_DEBIT", bank_debit},
                                           std::pair{"VISE::_GIVE_ITEM_TO_PED", give_item},
                                           std::pair{"VISE::_LOAD_OUTFIT_COLLECTION", load_outfit},
                                           std::pair{"VISE::_GET_OUTFIT_COLLECTION_ITEM", outfit_item}}) {
            if (value && name == known) {
                hash = value;
                return VISE_OK;
            }
        }
        return VISE_ERR_NOT_FOUND;
    }

    static veyron::arsenal::Place place(std::uint32_t weapon)
    {
        const auto* known = veyron::arsenal::find(weapon);
        require(known, weapon);
        return veyron::arsenal::place_of(known->kind);
    }

    bool has_room(std::uint32_t weapon) const
    {
        using veyron::arsenal::Place;
        const auto used = std::count_if(carried.begin(), carried.end(),
                                        [&](auto held) { return place(held) == place(weapon); });
        return used < (place(weapon) == Place::melee ? 1 : place(weapon) == Place::thrown ? 4 : 2);
    }

    void drop_first(veyron::arsenal::Place from)
    {
        const auto found = std::find_if(carried.begin(), carried.end(), [&](auto held) { return place(held) == from; });
        if (found != carried.end())
            carried.erase(found);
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
        if (hash == give_item) {
            const auto weapon = static_cast<std::uint32_t>(args[2]);
            require(count == 5 && entity == player && args[3] == 1 && (args[4] == 0 || args[4] == 2), hash);
            ++gives;
            if (refused.contains(weapon))
                return number(0);
            if (!has_room(weapon)) {
                if (args[4] != 2)
                    return number(1);
                ++swaps;
                drop_first(place(weapon));
            }
            carried.push_back(weapon);
            return number(1);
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
        const auto collection = static_cast<std::uint32_t>(args[0]);
        if (hash == load_outfit) {
            require(count == 1 && collections.contains(collection) && !collections[collection].empty(), hash);
            loading_outfit = collection;
            return number(1);
        }
        if (hash == outfit_item) {
            require(count == 2 && collections.contains(collection), hash);
            const auto& held = collections[collection];
            if (args[1] >= held.size())
                return number(0);
            const auto piece = *std::next(held.begin(), static_cast<std::ptrdiff_t>(args[1]));
            return number(std::uint64_t{piece.second} << 32 | piece.first);
        }
        switch (hash) {
        case MISC::_REQUEST_OUTFIT_COLLECTION:
            require(!count, hash);
            collections[next_collection];
            return number(next_collection++);
        case MISC::_RELEASE_OUTFIT_COLLECTION:
            require(count == 1 && collections.erase(collection), hash);
            return VISE_OK;
        case MISC::_COPY_PED_OUTFIT_TO_COLLECTION:
            require(count == 3 && entity == player && collections.contains(static_cast<std::uint32_t>(args[2])), hash);
            collections[static_cast<std::uint32_t>(args[2])] = worn;
            return number(1);
        case MISC::_INSERT_OUTFIT_COLLECTION_ITEM: {
            const auto item = static_cast<std::uint32_t>(args[1]);
            require(count == 2 && item && collections.contains(collection), hash);
            if (unknown_clothes.contains(item))
                return number(0);
            collections[collection][item] = static_cast<std::uint32_t>(args[1] >> 32);
            return number(1);
        }
        case MISC::_REMOVE_OUTFIT_COLLECTION_ITEMS_WITH_TAG: {
            require(count == 2 && collections.contains(collection), hash);
            auto& held = collections[collection];
            const auto tagged = std::find_if(held.begin(), held.end(), [&](const auto& piece) {
                return tags.contains(piece.first) && tags.at(piece.first) == static_cast<std::uint32_t>(args[1]);
            });
            if (tagged == held.end())
                return number(0);
            held.erase(tagged);
            return number(1);
        }
        case MISC::_GET_APPEARANCE_OF_OUTFIT_COLLECTION:
            require(count == 1 && collections.contains(collection), hash);
            return handle(loading_outfit == collection ? vise::NativeHandle{collection, 0xABCD00000001}
                                                       : vise::NativeHandle{0xFF, 0xDCBA00000000});
        case MISC::_HAS_OUTFIT_REQUEST_LOADED:
            require(count == 2 && args[0] == loading_outfit && args[1] == 1, hash);
            return number(outfit_polls-- <= 0);
        case INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED:
            require(count == 5 && entity == player && args[2] == loading_outfit && args[3] == 1 && !args[4] &&
                    collections.contains(loading_outfit), hash);
            ++dressings;
            worn = collections[loading_outfit];
            std::erase_if(worn, [&](const auto& piece) { return slipping_clothes.contains(piece.first); });
            return number(1);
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
        case WEAPON::IS_PED_CARRYING_WEAPON:
            require(count == 3 && entity == player, hash);
            return number(std::find(carried.begin(), carried.end(), static_cast<std::uint32_t>(args[2])) != carried.end());
        case WEAPON::_REMOVE_PED_WEAPONS_OF_TYPE: {
            require(count == 4 && entity == player && args[2] >= 1 && args[2] <= 3 && !args[3], hash);
            using veyron::arsenal::Place;
            drop_first(args[2] == 1 ? Place::melee : args[2] == 2 ? Place::handgun : Place::long_gun);
            return VISE_OK;
        }
        case WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON:
            require(count == 3 && entity == player, hash);
            return number(args[2] ^ 0xFF);
        case WEAPON::GET_MAX_AMMO:
            require(count == 4 && entity == player && args[2], hash);
            *reinterpret_cast<std::int32_t*>(args[2]) = 120;
            return number(1);
        case WEAPON::SET_PED_AMMO_BY_TYPE:
            require(count == 5 && entity == player && !args[4], hash);
            ammo[static_cast<std::uint32_t>(args[2] ^ 0xFF)] = static_cast<int>(args[3]);
            return VISE_OK;
        case WEAPON::SET_CURRENT_PED_WEAPON:
            require(count == 8 && entity == player, hash);
            in_hand = static_cast<std::uint32_t>(args[2]);
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE:
            require(count == 3 && known && entity != player, hash);
            power = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case VEHICLE::MODIFY_VEHICLE_TOP_SPEED:
            require(count == 3 && known && entity != player, hash);
            top_speed = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_REDUCE_GRIP:
            require(count == 3 && known && entity != player, hash);
            drifting = args[2] != 0;
            return VISE_OK;
        case VEHICLE::_SET_MIN_PETROL_LEVEL_FRACTION:
            require(count == 3 && known && entity != player, hash);
            lowest_fuel = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case VEHICLE::_HAS_NITROUS:
            require(count == 2 && known && entity != player, hash);
            return number(boost_part == 0x587B20F4 || tank > 0);
        case VEHICLE::_SET_NITROUS_LEVEL:
            require(count == 3 && known && entity != player, hash);
            nitrous = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case VEHICLE::_OVERRIDE_NITROUS_CAPACITY:
            require(count == 3 && known && entity != player, hash);
            tank = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case VEHICLE::_ADD_MOD_ITEM_TO_VEHICLE:
            if (const auto part = part_slots.find(static_cast<std::uint32_t>(args[2])); part != part_slots.end()) {
                require(count == 4 && known && !args[3] && !on_car.contains(part->second), hash);
                ++part_calls;
                if (!refused_parts.contains(part->first))
                    on_car[part->second] = part->first;
                return VISE_OK;
            }
            require(count == 4 && known && args[2] == 0x587B20F4 && !args[3] && !boost_part, hash);
            if (parts_fit)
                boost_part = static_cast<std::uint32_t>(args[2]);
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_LIGHTS:
            require(count == 3 && entity == vehicle && (args[2] == 1 || args[2] == 2), hash);
            headlights = static_cast<int>(args[2]);
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_FULLBEAM:
            require(count == 3 && entity == vehicle, hash);
            full_beam = args[2] != 0;
            return VISE_OK;
        case VEHICLE::_SET_VEHICLE_ALL_LIGHTS_ON:
            require(count == 3 && entity == vehicle, hash);
            ++hazard_calls;
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS:
            require(count == 4 && entity == vehicle && args[2] <= 1, hash);
            (args[2] ? left_indicator : right_indicator) = args[3] != 0;
            return VISE_OK;
        case VEHICLE::_SET_LIGHTS_STATE:
            require(count == 6 && entity == vehicle && !args[4] && !args[5], hash);
            if (args[3])
                light_groups.insert(static_cast<std::uint32_t>(args[2]));
            return VISE_OK;
        case VEHICLE::_SET_LIGHTS_TO_CONTROL_INPUT_STATE:
            require(count == 6 && entity == vehicle && !args[3] && !args[4] && !args[5], hash);
            light_groups.erase(static_cast<std::uint32_t>(args[2]));
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_SIREN:
            require(count == 3 && entity == vehicle, hash);
            siren = args[2] != 0;
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS:
            require(count == 3 && entity == vehicle, hash);
            muted_siren = args[2] != 0;
            return VISE_OK;
        case VEHICLE::GET_VEHICLE_DIRT_LEVEL:
            require(count == 2 && entity == vehicle, hash);
            return number(real(dirt));
        case VEHICLE::SET_VEHICLE_DIRT_LEVEL:
            dirt = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            require(count == 3 && entity == vehicle && dirt >= 0 && dirt <= 1, hash);
            washes += dirt == 0;
            return VISE_OK;
        case VEHICLE::GET_VEHICLE_PLATE_TYPE:
            require(count == 2 && known && entity != player, hash);
            return number(static_cast<std::uint64_t>(plate_type));
        case VEHICLE::_RESET_VEHICLE_NUMBER_PLATE_TEXT:
            require(count == 2 && entity == vehicle, hash);
            ++plates;
            return VISE_OK;
        case TASK::TASK_START_SCENARIO_IN_PLACE_HASH:
            require(count == 8 && entity == player && args[2] && static_cast<std::int32_t>(args[3]) == -1 && args[4] &&
                    !args[5] && std::bit_cast<float>(static_cast<unsigned>(args[6])) == -1.f && !args[7], hash);
            scenario = static_cast<std::uint32_t>(args[2]);
            return VISE_OK;
        case VEHICLE::GET_PED_IN_VEHICLE_SEAT:
            require(count == 3 && entity == vehicle && static_cast<std::int32_t>(args[2]) == -1, hash);
            return handle(!in_vehicle ? driver : passenger ? vise::NativeHandle{} : player);
        case PLAYER::GET_PLAYERS_LAST_VEHICLE:
            require(!count, hash);
            return handle(last);
        case ENTITY::GET_ENTITY_MODEL:
            require(count == 2 && known, hash);
            return number(entity == vehicle ? model : requested);
        case PATH::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING:
            require(count == 5 && args[2] && args[2] % 16 == 0 && args[3] && args[4] == 1, hash);
            if (road)
                std::copy_n(&road->x, 3, reinterpret_cast<float*>(args[2]));
            return number(road.has_value());
        case PED::SET_DRIVER_ABILITY:
        case PED::SET_DRIVER_AGGRESSIVENESS:
            require(count == 3 && entity == player, hash);
            return VISE_OK;
        case TASK::TASK_VEHICLE_DRIVE_WANDER:
            require(count == 7 && entity == player && args[2] == vehicle.lo && args[6] == 1, hash);
            task = Task::route;
            driving_flags = static_cast<std::uint32_t>(args[5]);
            ++tasks;
            return VISE_OK;
        case TASK::TASK_VEHICLE_DRIVE_TO_COORD:
            require(count == 12 && entity == player && args[2] == vehicle.lo && args[7] == 1 && !args[8], hash);
            task = Task::road;
            driving_flags = static_cast<std::uint32_t>(args[9]);
            ++tasks;
            return VISE_OK;
        case TASK::SET_DRIVE_TASK_DRIVING_STYLE:
            require(count == 3 && entity == player && args[2] == driving_flags, hash);
            return VISE_OK;
        case TASK::SET_DRIVE_TASK_CRUISE_SPEED:
            require(count == 3 && entity == player, hash);
            cruise = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case TASK::CLEAR_PED_TASKS:
            require(count == 3 && known && entity != vehicle, hash);
            task = Task::none;
            scenario = 0;
            return VISE_OK;
        case VEHICLE::SET_VEHICLE_FORWARD_SPEED:
            require(count == 4 && entity == vehicle && !args[3], hash);
            speed = std::bit_cast<float>(static_cast<unsigned>(args[2]));
            return VISE_OK;
        case PED::IS_PED_ON_FOOT:
            require(count == 2 && entity == player, hash);
            return number(!in_vehicle);
        case ENTITY::SET_ENTITY_COLLISION:
            require(count == 5 && known && args[2] == args[3] && !args[4], hash);
            mark(passable, !args[2]);
            return VISE_OK;
        case ENTITY::IS_ENTITY_IN_AIR:
            require(count == 2 && known, hash);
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
            require(count == 2 && (entity == player || entity == vehicle), hash);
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
        case ENTITY::GET_ENTITY_VELOCITY:
            require(count == 3 && known && entity != player && static_cast<std::int32_t>(args[2]) == -1, hash);
            return vector(car_velocity);
        case CAMERA::GET_GAMEPLAY_CAM_COORD:
            require(!count, hash);
            return vector(game_camera);
        case CAMERA::GET_GAMEPLAY_CAM_ROT:
            require(count == 1 && args[0] == 2, hash);
            return vector(game_view);
        case CAMERA::CREATE_CAMERA_WITH_PARAMS:
            require(count == 8 && args[6] == 1 && args[7] == 2, hash);
            if (args[0] == refused_camera)
                return number(static_cast<std::uint64_t>(-1));
            cameras[cameras_made] = {decode(1), decode(3), std::bit_cast<float>(static_cast<unsigned>(args[5]))};
            return number(static_cast<std::uint64_t>(cameras_made++));
        case CAMERA::DOES_CAM_EXIST:
            require(count == 1, hash);
            return number(cameras.contains(static_cast<std::int32_t>(args[0])));
        case CAMERA::SET_CAM_ACTIVE:
            require(count == 2 && cameras.contains(static_cast<std::int32_t>(args[0])), hash);
            cameras[static_cast<std::int32_t>(args[0])].active = args[1] != 0;
            return VISE_OK;
        case CAMERA::DESTROY_CAM:
            require(count == 2 && cameras.erase(static_cast<std::int32_t>(args[0])) == 1, hash);
            return VISE_OK;
        case CAMERA::RENDER_SCRIPT_CAMS:
            require(count == 6, hash);
            filming = args[0] != 0;
            return VISE_OK;
        case CAMERA::IS_CAM_RENDERING:
            require(count == 1, hash);
            return number(filming && camera_draws && cameras.contains(static_cast<std::int32_t>(args[0])));
        case CAMERA::GET_FINAL_RENDERED_CAM_COORD:
            require(!count, hash);
            return vector(filming && camera_draws && !cameras.empty() ? cameras.begin()->second.at : game_camera);
        case CAMERA::SET_CAM_COORD:
            require(count == 4 && filming && cameras.contains(static_cast<std::int32_t>(args[0])), hash);
            cameras[static_cast<std::int32_t>(args[0])].at = decode(1);
            return VISE_OK;
        case CAMERA::SET_CAM_ROT:
            require(count == 5 && filming && args[3] == 2, hash);
            cameras[static_cast<std::int32_t>(args[0])].rotation = decode(1);
            return VISE_OK;
        case CAMERA::SET_CAM_FOV:
            require(count == 2 && filming, hash);
            cameras[static_cast<std::int32_t>(args[0])].fov = std::bit_cast<float>(static_cast<unsigned>(args[1]));
            return VISE_OK;
        case PAD::GET_CONTROL_UNBOUND_NORMAL:
        case PAD::GET_CONTROL_NORMAL:
            require(count == 2 && !args[0] && filming, hash);
            return number(real(args[1] == vise::game::joaat32("INPUT_LOOK_LR") ? mouse_x : mouse_y));
        case ENTITY::SET_ENTITY_VELOCITY:
            if (count == 4 && known && entity != player) {
                require(!frozen.contains(entity.lo), hash);
                car_velocity = decode(2);
                return VISE_OK;
            }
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
            require(count == 3 && known && entity != player, hash);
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
            require(count == 4 && args[2], hash);
            if (const auto floor = roof && decode(0).z > *roof ? roof : ground; floor && decode(0).z > *floor) {
                *reinterpret_cast<float*>(args[2]) = *floor;
                return number(1);
            }
            return number(0);
        case MISC::GET_GAME_TIMER:
            require(!count, hash);
            return number(static_cast<std::uint64_t>(game_time));
        case MAP::SET_MINIMAP_FOW_REVEAL_COORDINATE:
            require(count == 3 && args[2] == 0x36548962 && std::abs(decode(0).x) <= 10500, hash);
            ++cleared_points;
            return VISE_OK;
        case MAP::_SET_MINIMAP_FOW_SHOULD_UPDATE:
            require(count == 2 && args[0] == 1 && args[1] == 0x36548962, hash);
            fog_updated = true;
            return VISE_OK;
        case MAP::_IS_LOCATION_REVEALED_IN_FOW_AREA:
            require(count == 3 && args[2] == 0x36548962, hash);
            return number(fog_updated);
        case LAW::_SET_WANTED_ACTION_IGNORED_FOR_PED:
            require(count == 3 && known, hash);
            mark(unpunished, args[2] != 0);
            return VISE_OK;
        case LAW::_SUPPRESS_WITNESS_REPORTS_FOR_PED:
            require(count == 3 && known, hash);
            mark(unreported, args[2] != 0);
            return VISE_OK;
        case LAW::_CLEAR_CRIME_RECORD_FOR_PED:
            require(count == 3 && entity == player && args[2] == 1 && !cleaned, hash);
            ++cleaned;
            return VISE_OK;
        case LAW::_ABSOLVE_PED_CRIMES:
        case LAW::_ABSOLVE_PED_RECOGNITION:
            require(count == 5 && entity == player && !args[2] && !args[3] && !args[4] && cleaned, hash);
            ++cleaned;
            return VISE_OK;
        case LAW::_ABSOLVE_PED_FROM_WITNESSES:
            require(count == 4 && entity == player && !args[2] && args[3] == 1 && cleaned == 2, hash);
            ++cleaned;
            return VISE_OK;
        case PLAYER::_GET_PLAYER_CHARACTER_HASH:
            require(count == 1 && !args[0], hash);
            return number(character);
        case PLAYER::_GET_STORY_CHARACTER_TEMPERAMENT_VALUE:
            require(count == 1 && (args[0] == 0x257E5BAC || args[0] == 0x2FE5AF54), hash);
            return number(real(temper_score));
        case PLAYER::_GET_STORY_CHARACTER_TEMPERAMENT_LEVEL:
            require(count == 1 && (args[0] == 0x257E5BAC || args[0] == 0x2FE5AF54), hash);
            return number(temper_score > -11 ? 7 : temper_score > -41 ? 5 : temper_score > -71 ? 4 : 2);
        case PLAYER::_GET_STORY_CHARACTER_TEMPERAMENT_CONDITION:
            require(count == 1 && (args[0] == 0x257E5BAC || args[0] == 0x2FE5AF54), hash);
            return number(static_cast<std::uint64_t>(temper_condition));
        case PLAYER::_SET_STORY_CHARACTER_TEMPERAMENT_CONDITION:
            require(count == 2 && !args[1], hash);
            temper_condition = 0;
            return VISE_OK;
        case PLAYER::_SET_STORY_CHARACTER_TEMPERAMENT_VALUE:
            require(count == 2 && !temper_condition, hash);
            if (apply)
                temper_score = std::bit_cast<float>(static_cast<unsigned>(args[1]));
            return VISE_OK;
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
            if (!args[3])
                return handle(traffic_ahead && decode(0).y > position.y ? spawned : vise::NativeHandle{});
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
            require(count == 3 && known && (args[2] == 0x8C570222 || args[2] == 0xCF237743), hash);
            return number(args[2] == 0xCF237743 ? boost_part : tracker);
        case VEHICLE::_GET_VEHICLE_MOD_ITEM_SLOT:
            require(count == 1 && part_slots.contains(static_cast<std::uint32_t>(args[0])), hash);
            return number(part_slots.at(static_cast<std::uint32_t>(args[0])));
        case VEHICLE::_GET_PURCHASABLE_PAINT_RGB: {
            require(count == 4 && args[1] && args[2] && args[3], hash);
            const auto paint = paints.find(static_cast<std::uint32_t>(args[0]));
            if (paint == paints.end())
                return number(0);
            for (std::size_t i = 0; i < 3; ++i)
                *reinterpret_cast<std::int32_t*>(args[i + 1]) = paint->second[i];
            return number(1);
        }
        case VEHICLE::_REMOVE_MOD_ITEM_FROM_VEHICLE:
            if (const auto part = part_slots.find(static_cast<std::uint32_t>(args[2])); part != part_slots.end()) {
                require(count == 3 && known && on_car.contains(part->second) && on_car[part->second] == part->first, hash);
                ++part_calls;
                on_car.erase(part->second);
                return VISE_OK;
            }
            require(count == 3 && known && args[2] && (args[2] == tracker || args[2] == boost_part), hash);
            (args[2] == tracker ? tracker : boost_part) = 0;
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
