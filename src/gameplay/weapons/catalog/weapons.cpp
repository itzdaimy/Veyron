#include "weapons.hpp"

#include <algorithm>

namespace veyron::arsenal {

static constexpr Weapon weapon_table[] = {
    {0x63701876, "Duke 1922", Kind::pistol},
    {0x29EB8AE0, "Fairview Kalinga .50", Kind::pistol},
    {0xB46F4EFE, "Girardi ES18", Kind::pistol},
    {0x362C337E, "Girardi ES9", Kind::pistol},
    {0x5875B5DC, "Klose K17", Kind::pistol},
    {0x58A6DAA2, "Klose K17 MCD", Kind::pistol},
    {0x9FCAD864, "Schlamm DRX", Kind::pistol},
    {0xA0F6D6A7, "Scorpio Nipper .38", Kind::pistol},
    {0x63900E61, "Duke Mustang .357", Kind::revolver},
    {0xB0942FB7, "Hawk & Little .38", Kind::revolver},
    {0x796A1F2A, "Hawk & Little Morgan", Kind::revolver},
    {0xA96D4140, "Scorpio Akulus", Kind::revolver},
    {0x40C2BFB8, "Wortham WCR1", Kind::revolver},
    {0x78F78BAD, "AdB PD-90", Kind::smg},
    {0x5EA6E528, "BZI Vatra", Kind::smg},
    {0x3B209582, "Deever Tech DSG", Kind::smg},
    {0x42A2194A, "Schlamm DW-9", Kind::smg},
    {0x9B877501, "Vom Feuer VF5", Kind::smg},
    {0xEDDA1BF8, "Vom Feuer VF5C", Kind::smg},
    {0x241C85A2, "Wortham W-10", Kind::smg},
    {0x817F229B, "Zhang Wu Type 9", Kind::smg},
    {0x73C0E6BD, "Fortune & Son Gorse 425", Kind::shotgun},
    {0xF238661C, "Fortune & Son Moreland 850", Kind::shotgun},
    {0x2E40179C, "Girardi AZ1200", Kind::shotgun},
    {0xA4C51AAE, "Girardi Super400", Kind::shotgun},
    {0x218CBD7D, "Girardi Verro", Kind::shotgun},
    {0x8A47693C, "Goodwin Comshot 12", Kind::shotgun},
    {0x62315124, "Kozlov KVGA-12", Kind::shotgun},
    {0x6EE185AC, "Mason & Keen Longshot", Kind::shotgun},
    {0xDD26FA33, "Mason & Keen Shortstraw", Kind::shotgun},
    {0x3A7F4DE1, "Shrewsbury Drifter", Kind::shotgun},
    {0xF6A49C8C, "Shrewsbury Hobo", Kind::shotgun},
    {0xD20C3144, "AdB FRA", Kind::rifle},
    {0x298D4E30, "Duke 556", Kind::rifle},
    {0x1CDD313E, "Hillinger Heathen", Kind::rifle},
    {0x01B42DD9, "Kozlov Hind", Kind::rifle},
    {0x5DD5E66D, "Kozlov KZ-59", Kind::rifle},
    {0xB371B958, "Vom Feuer VF-G1", Kind::rifle},
    {0xE685E32F, "Hawk & Little Mediator", Kind::rifle},
    {0xACBF3E81, "Hillinger M306", Kind::rifle},
    {0xCF339C0D, "Hillinger M306 TMR", Kind::rifle},
    {0x77080F3E, "Wortham W-14", Kind::rifle},
    {0x5694B416, "Wortham W-22", Kind::rifle},
    {0xF6F083A9, "Fairview FF-50", Kind::sniper},
    {0x2F824957, "Fairview FF-SR", Kind::sniper},
    {0x13A8DC79, "Fortune & Son Laird 350", Kind::sniper},
    {0x3DB03763, "Shrewsbury SM-69", Kind::sniper},
    {0xC4E9D4ED, "Shrewsbury SMS-01", Kind::sniper},
    {0xD1882243, "AdB M350 Combat MG", Kind::heavy},
    {0xF2FB85F4, "Goodwin LMG 6", Kind::heavy},
    {0x9C7767FE, "Arras Bullhead", Kind::heavy},
    {0x7115D13A, "Deever Tech GLR40", Kind::heavy},
    {0x1FEF3CBD, "Hauners H-AT RPG", Kind::heavy},
    {0x9A605B86, "Hillinger Boomer", Kind::heavy},
    {0xCECD88AB, "Arras Flasher", Kind::heavy},
    {0x5DDF8E20, "Hauners H-AT Homing", Kind::heavy},
    {0xA856495A, "Aluminum Bat", Kind::melee},
    {0x29E48687, "Baseball Bat", Kind::melee},
    {0x304358ED, "Baton", Kind::melee},
    {0xE9578D10, "Brass Knuckles", Kind::melee},
    {0x8D6185FC, "Bushcraft Knife", Kind::melee},
    {0x98E79C22, "Chef's Knife", Kind::melee},
    {0xF59F9D17, "Claw Hammer", Kind::melee},
    {0xD5B28DE0, "Cleaver", Kind::melee},
    {0x92B24A47, "Club Hammer", Kind::melee},
    {0x4969611C, "Combat Knife", Kind::melee},
    {0xD39BACD9, "Crowbar", Kind::melee},
    {0xEC26DA4A, "Diving Knife", Kind::melee},
    {0xBB98E9A9, "EDC Knife", Kind::melee},
    {0x1F1A340C, "Fillet Knife", Kind::melee},
    {0x6B992EEE, "Hunting Knife", Kind::melee},
    {0xED6E6008, "Machete", Kind::melee},
    {0x72E7B75C, "Mallet", Kind::melee},
    {0x2EDAFB4B, "Pipe", Kind::melee},
    {0xDC972F17, "Pipe Wrench", Kind::melee},
    {0x25DCBACC, "Pool Cue", Kind::melee},
    {0xFB1F3128, "Shovel", Kind::melee},
    {0x027DF103, "Sledgehammer", Kind::melee},
    {0x44B3E022, "Spade", Kind::melee},
    {0xA17B7528, "Survival Knife", Kind::melee},
    {0x3DEF9F33, "Switchblade", Kind::melee},
    {0xC64CC482, "Torque Wrench", Kind::melee},
    {0x8A545EC9, "Vegetable Knife", Kind::melee},
    {0x6531E559, "Wrench", Kind::melee},
    {0x82ACE2D4, "Flash Grenade", Kind::thrown},
    {0xC24E18BF, "Frag Grenade", Kind::thrown},
    {0x517AB3F0, "Molotov", Kind::thrown},
    {0x25EAE03C, "Sticky Bomb", Kind::thrown},
    {0x7F0243FE, "Pistol", Kind::pistol},
    {0xE33BF980, "Shotgun", Kind::shotgun},
    {0xA13BCF8E, "Assault Rifle", Kind::rifle},
    {0x3BB4EDF6, "Claw Hammer", Kind::melee},
    {0x573FE73A, "Claw Hammer", Kind::melee},
    {0x2ADA4BA0, "Pipe Wrench", Kind::melee},
    {0x57DF654F, "Shovel", Kind::melee},
    {0xCD41EFD4, "Shovel", Kind::melee},
    {0x535741A4, "Wrench", Kind::melee}
};

static constexpr std::size_t shown_weapons = 88;

std::span<const Weapon> weapons() noexcept
{
    return weapon_table;
}

std::span<const Weapon> weapons(Kind kind) noexcept
{
    const std::span<const Weapon> shown(weapon_table, shown_weapons);
    const auto same_kind = [kind](const Weapon& weapon) { return weapon.kind == kind; };
    const auto first = std::find_if(shown.begin(), shown.end(), same_kind);
    const auto last = std::find_if_not(first, shown.end(), same_kind);
    return {first, last};
}

const Weapon* find(std::uint32_t hash) noexcept
{
    const auto found = std::find_if(std::begin(weapon_table), std::end(weapon_table),
                                    [hash](const Weapon& weapon) { return weapon.hash == hash; });
    return found == std::end(weapon_table) ? nullptr : found;
}

}
