#include "loyalty.hpp"

namespace veyron {

using vise::NativeHandle;
using vise::game::NativeInvoker;
using vise::game::PedConfigFlag;
using namespace vise::natives;

static constexpr std::int32_t raises_no_wanted_level = 7;
static constexpr std::int32_t can_attack_friends = 33;
static constexpr std::int32_t stays_out_of_group_cars = 41;

struct Switch {
    std::int32_t number;
    bool on;
};

static constexpr Switch flags[] = {
    {raises_no_wanted_level, true},
    {can_attack_friends, false},
    {stays_out_of_group_cars, false},
    {PedConfigFlag::kDisableExplosionReactions, true},
    {PedConfigFlag::kNeverLeavesGroup, true},
    {PedConfigFlag::kKeepRelationshipGroupAfterCleanUp, true}
};

static constexpr Switch combat_habits[] = {
    {6, true}, {7, true}, {8, false}, {36, true}, {38, true}, {42, true}, {43, true}, {65, false}, {107, true}
};

static NativeHandle group_of(NativeInvoker game, NativeHandle leader) noexcept
{
    auto group = game.call<NativeHandle>(PED::GET_PED_GROUP_INDEX, leader);
    if (group.valid() && game.call<bool>(PED::DOES_GROUP_EXIST, group))
        return group;
    group = game.call<NativeHandle>(PED::CREATE_GROUP);
    if (group.valid())
        game.invoke_void(PED::SET_PED_AS_GROUP_LEADER, leader, group, true);
    return group;
}

static void join_group(NativeInvoker game, NativeHandle leader, NativeHandle guard) noexcept
{
    constexpr float separation = 250.f;
    constexpr std::int32_t loose_formation = 0;
    const auto group = group_of(game, leader);
    if (!group.valid())
        return;
    game.invoke_void(PED::SET_GROUP_SEPARATION_RANGE, group, separation);
    game.invoke_void(PED::SET_GROUP_FORMATION, group, loose_formation);
    game.invoke_void(PED::SET_PED_AS_GROUP_MEMBER, guard, group);
    game.invoke_void(PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER, guard, group, true);
}

static void pick_side(NativeInvoker game, NativeHandle leader, NativeHandle guard) noexcept
{
    const auto side = game.call<std::uint32_t>(PED::GET_PED_RELATIONSHIP_GROUP_HASH, leader);
    if (!side)
        return;
    game.invoke_void(PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH, guard, side);
    game.invoke_void(PED::SET_PED_RELATIONSHIP_GROUP_HASH, guard, side);
}

bool is_police(NativeInvoker game, NativeHandle ped) noexcept
{
    const auto side = game.call<std::uint32_t>(PED::GET_PED_RELATIONSHIP_GROUP_HASH, ped);
    return side == vise::game::Ped::kRelCop || side == vise::game::Ped::kRelLaw;
}

void enlist(NativeInvoker game, NativeHandle leader, NativeHandle guard) noexcept
{
    constexpr std::int32_t professional = 2;
    constexpr std::int32_t perfect_aim = 100;
    const vise::game::Entity entity(game, guard);
    game.invoke_void(ENTITY::SET_ENTITY_AS_MISSION_ENTITY, guard, true, true);
    entity.set_visible(true);
    entity.reset_alpha();
    join_group(game, leader, guard);
    pick_side(game, leader, guard);
    for (const auto& [flag, on] : flags)
        game.invoke_void(PED::SET_PED_CONFIG_FLAG, guard, flag, on);
    for (const auto& [habit, on] : combat_habits)
        game.invoke_void(PED::SET_PED_COMBAT_ATTRIBUTES, guard, habit, on);
    game.invoke_void(PED::SET_PED_KEEP_TASK, guard, true);
    game.invoke_void(PED::SET_PED_FLEE_ATTRIBUTES, guard, std::int32_t{0}, false);
    game.invoke_void(PED::SET_PED_COMBAT_ABILITY, guard, professional);
    game.invoke_void(PED::SET_PED_ACCURACY, guard, perfect_aim);
    game.invoke_void(PED::_BUDDY_ADD_PED, leader, guard);
    game.invoke_void(PED::_SET_ENABLE_BUDDY_MODE, guard, true);
}

void keep_loyal(NativeInvoker game, NativeHandle leader, NativeHandle guard) noexcept
{
    pick_side(game, leader, guard);
    game.invoke_void(PED::SET_PED_CONFIG_FLAG, guard, can_attack_friends, false);
    if (game.call<bool>(PED::IS_PED_FLEEING, guard))
        vise::game::Task(game).clear_ped_tasks_immediately(guard);
}

void let_go(NativeInvoker game, NativeHandle guard) noexcept
{
    vise::game::Entity(game, guard).set_invincible(false);
    game.invoke_void(PED::SET_PED_CONFIG_FLAG, guard, PedConfigFlag::kNeverLeavesGroup, false);
    game.invoke_void(PED::_SET_ENABLE_BUDDY_MODE, guard, false);
    game.invoke_void(PED::REMOVE_PED_FROM_GROUP, guard);
    game.invoke_void(PED::SET_PED_KEEP_TASK, guard, false);
    alignas(16) NativeHandle handle = guard;
    game.invoke_void(ENTITY::SET_PED_AS_NO_LONGER_NEEDED, &handle);
}

}
