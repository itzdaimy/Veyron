#pragma once

#include "world.hpp"

#include <cmath>
#include <map>
#include <optional>
#include <set>

namespace test {

struct Person {
    std::uint64_t model = 0;
    vise::Vec3 position{};
    vise::NativeHandle ride{};
    std::set<std::uint32_t> weapons;
    std::uint32_t side = 1, in_hand = 0;
    int health = 40, gives = 0, clears = 0;
    bool dead = false, invincible = false, grouped = false, mission = false, buddy = false;
    bool shooting = false, fleeing = false, let_go = false;
};

struct Crowd {
    static constexpr std::uint32_t players_side = 0x6F0783F5;
    std::uint64_t create = 0xCA5400000007ULL;
    std::map<std::uint64_t, Person> people;
    std::uint64_t next = 500, requested = 0, freed = 0;
    bool shows_up = true, loads = true, weapons_arrive = true;
    std::uint32_t arriving_side = 1;
    int seats = 3, created = 0, deleted = 0;

    static vise::NativeHandle handle_of(std::uint64_t id) { return {id, id << 8}; }

    std::uint64_t add(std::uint64_t model, vise::Vec3 position)
    {
        people[++next] = {.model = model, .position = position, .side = arriving_side};
        return next;
    }

    bool resolve(std::string_view name, std::uint64_t& hash) const
    {
        if (name != "VISE::_CREATE_PED" || !create)
            return false;
        hash = create;
        return true;
    }

    std::optional<vise_status_t> invoke(const World& world, std::uint64_t hash, vise_native_ctx_v1& call)
    {
        using namespace vise::natives;
        const auto& args = call.args;
        const auto count = call.arg_count;
        const auto real = [&](int index) { return std::bit_cast<float>(static_cast<unsigned>(args[index])); };
        const auto decode = [&](int index) {
            return vise::Vec3{real(index), std::bit_cast<float>(static_cast<unsigned>(args[index] >> 32)), real(index + 1)};
        };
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
        const auto need = [&](bool valid) { World::require(valid, hash); };

        if (hash == create) {
            need(count == 4 && args[0] == requested);
            ++created;
            if (shows_up)
                add(args[0], decode(1));
            return number(1);
        }
        switch (hash) {
        case STREAMING::REQUEST_MODEL:
            requested = args[0];
            return std::nullopt;
        case STREAMING::HAS_MODEL_LOADED:
            if (!loads)
                return number(0);
            return std::nullopt;
        case STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED:
            freed = args[0];
            return std::nullopt;
        case PED::GET_CLOSEST_PED: {
            need(count == 10 && args[3] == 1 && args[4] == 1 && args[5] && args[5] % 16 == 0);
            auto nearest = real(2);
            vise::NativeHandle found{};
            for (const auto& [id, person] : people) {
                const auto at = decode(0);
                const float away = std::hypot(person.position.x - at.x, person.position.y - at.y, person.position.z - at.z);
                if (away < nearest) {
                    nearest = away;
                    found = handle_of(id);
                }
            }
            *reinterpret_cast<vise::NativeHandle*>(args[5]) = found;
            return number(found.valid());
        }
        case PED::DELETE_PED:
        case ENTITY::SET_PED_AS_NO_LONGER_NEEDED: {
            need(count == 1 && args[0] % 16 == 0);
            auto& ped = *reinterpret_cast<vise::NativeHandle*>(args[0]);
            need(people.contains(ped.lo) && people[ped.lo].mission);
            if (hash == PED::DELETE_PED) {
                people.erase(ped.lo);
                ++deleted;
            } else {
                people[ped.lo].let_go = true;
            }
            ped = {};
            return VISE_OK;
        }
        case VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS:
            need(count == 2 && args[0] == world.vehicle.lo);
            return number(static_cast<std::uint64_t>(seats));
        case VEHICLE::IS_VEHICLE_SEAT_FREE: {
            need(count == 3 && args[0] == world.vehicle.lo && static_cast<int>(args[2]) < seats);
            int riding = 0;
            for (const auto& [id, person] : people)
                riding += person.ride.valid();
            return number(static_cast<int>(args[2]) >= riding);
        }
        case PED::GET_PED_GROUP_INDEX:
            need(count == 2 && args[0] == world.player.lo);
            return handle({});
        case PED::CREATE_GROUP:
            return handle({77, 7700});
        case PED::SET_PED_AS_GROUP_LEADER:
            need(count == 5 && args[0] == world.player.lo && args[2] == 77 && args[4] == 1);
            return VISE_OK;
        case PED::SET_GROUP_SEPARATION_RANGE:
        case PED::SET_GROUP_FORMATION:
            need(count == 3 && args[0] == 77);
            return VISE_OK;
        case PED::_BUDDY_ADD_PED:
            need(count == 4 && args[0] == world.player.lo && people.contains(args[2]));
            return VISE_OK;
        case PED::GET_PED_RELATIONSHIP_GROUP_HASH:
            if (args[0] == world.player.lo)
                return number(players_side);
            break;
        default:
            break;
        }

        if (hash == ENTITY::DOES_ENTITY_EXIST && args[0] >= 500 && args[0] <= next)
            return number(people.contains(args[0]));
        const auto found = people.find(args[0]);
        if (found == people.end() || args[1] != handle_of(args[0]).hi)
            return std::nullopt;
        auto& person = found->second;
        const auto weapon = static_cast<std::uint32_t>(args[2]);
        if (hash == world.give_item) {
            need(count == 5 && args[3] == 1 && (args[4] == 0 || args[4] == 2));
            ++person.gives;
            if (weapons_arrive)
                person.weapons.insert(weapon);
            return number(1);
        }
        switch (hash) {
        case ENTITY::IS_ENTITY_DEAD: return number(person.dead);
        case ENTITY::GET_ENTITY_MODEL: return number(person.model);
        case ENTITY::GET_ENTITY_COORDS:
            call.return_count = 2;
            call.returns[0] = std::bit_cast<unsigned>(person.position.x) |
                              static_cast<std::uint64_t>(std::bit_cast<unsigned>(person.position.y)) << 32;
            call.returns[1] = std::bit_cast<unsigned>(person.position.z);
            return VISE_OK;
        case ENTITY::_SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET:
            person.position = decode(2);
            person.ride = {};
            return VISE_OK;
        case ENTITY::SET_ENTITY_AS_MISSION_ENTITY:
            person.mission = true;
            return VISE_OK;
        case ENTITY::SET_ENTITY_INVINCIBLE:
            person.invincible = args[2] != 0;
            return VISE_OK;
        case PED::GET_VEHICLE_PED_IS_USING: return handle(person.ride);
        case TASK::TASK_WARP_PED_INTO_VEHICLE:
            need(count == 5 && args[2] == world.vehicle.lo && static_cast<std::int32_t>(args[4]) >= 0);
            person.ride = {args[2], args[3]};
            return VISE_OK;
        case TASK::TASK_LEAVE_ANY_VEHICLE:
            person.ride = {};
            return VISE_OK;
        case TASK::CLEAR_PED_TASKS_IMMEDIATELY:
            person.fleeing = false;
            ++person.clears;
            return VISE_OK;
        case PED::IS_PED_SHOOTING: return number(person.shooting);
        case PED::IS_PED_FLEEING: return number(person.fleeing);
        case PED::GET_PED_RELATIONSHIP_GROUP_HASH: return number(person.side);
        case PED::SET_PED_RELATIONSHIP_GROUP_HASH:
            person.side = weapon;
            return VISE_OK;
        case PED::SET_PED_AS_GROUP_MEMBER:
            need(count == 4 && args[2] == 77);
            person.grouped = true;
            return VISE_OK;
        case PED::REMOVE_PED_FROM_GROUP:
            person.grouped = false;
            return VISE_OK;
        case PED::_SET_ENABLE_BUDDY_MODE:
            person.buddy = args[2] != 0;
            return VISE_OK;
        case WEAPON::IS_PED_CARRYING_WEAPON: return number(person.weapons.contains(weapon));
        case WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON: return number(1);
        case WEAPON::GET_MAX_AMMO:
            *reinterpret_cast<std::int32_t*>(args[2]) = 120;
            return number(1);
        case WEAPON::SET_CURRENT_PED_WEAPON:
            person.in_hand = weapon;
            return VISE_OK;
        case PED::GET_PED_MAX_HEALTH: return number(200);
        case ENTITY::SET_ENTITY_HEALTH:
            person.health = static_cast<int>(args[2]);
            return VISE_OK;
        case PED::_GET_PED_MAX_ARMOUR_ON_BODY_PART: return number(std::bit_cast<unsigned>(50.f));
        case PED::_FORCE_SET_PED_ARMOUR_ON_BODY_PART:
        case ENTITY::SET_ENTITY_VISIBLE:
        case ENTITY::RESET_ENTITY_ALPHA:
        case PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER:
        case PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH:
        case PED::SET_PED_CONFIG_FLAG:
        case PED::SET_PED_COMBAT_ATTRIBUTES:
        case PED::SET_PED_KEEP_TASK:
        case PED::SET_PED_FLEE_ATTRIBUTES:
        case PED::SET_PED_COMBAT_ABILITY:
        case PED::SET_PED_ACCURACY:
        case WEAPON::SET_PED_AMMO_BY_TYPE:
            return VISE_OK;
        default:
            return std::nullopt;
        }
    }
};

}
