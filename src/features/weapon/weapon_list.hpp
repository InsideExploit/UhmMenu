#pragma once

#include <cstdint>

// every spec name below exists in the 1.0.2.1 game data, the key the give item creator looks up is its joaat.
// the loadout column names a ped loadout from the game data that holds that weapon, used as a fallback
struct weapon_entry
{
    const char* m_label;
    const char* m_spec;
    const char* m_loadout;
};

struct weapon_category
{
    const char* m_title;
    const char* m_label;
    const weapon_entry* m_entries;
    int32_t m_count;
};

static const weapon_entry g_weapons_pistols[] =
{
    { "Polymer pistol", "weaponspec_pistol_polymer_default", "LO_MISSION_DEFAULT_PISTOL" },
    { "Polymer pistol, auto", "weaponspec_pistol_polymer_auto", nullptr },
    { "Service pistol", "weaponspec_pistol_service_default", "LO_MISSION_DEFAULT_PISTOL_SERVICE" },
    { "Military pistol", "weaponspec_pistol_military_default", "LO_BIL_FINAL_JASON" },
    { "Military pistol, burst", "weaponspec_pistol_military_burst", nullptr },
    { "Tactical pistol", "weaponspec_pistol_tactical_default", "LO_MENDEZ" },
    { "Civilian pistol", "weaponspec_pistol_civilian_default", "LO_CLB_TOWER_S4S_PISTOL_PANTS" },
    { "Fifty cal pistol", "weaponspec_pistol_fiftycal_default", "LO_AG_TSS_SCAV_PISTOL" },
};

static const weapon_entry g_weapons_revolvers[] =
{
    { "Civilian revolver", "weaponspec_revolver_civilian_default", "LO_MISSION_DEFAULT_REVOLVER_CIVILIAN" },
    { "Compact revolver", "weaponspec_revolver_compact_default", "LO_MISSION_DEFAULT_REVOLVER_COMPACT" },
    { "Magnum revolver", "weaponspec_revolver_magnum_default", "LO_BIL_CONFR_GIORGIO" },
    { "Heavy revolver", "weaponspec_revolver_heavy_default", nullptr },
    { "Long revolver", "weaponspec_revolver_long_default", nullptr },
};

static const weapon_entry g_weapons_smgs[] =
{
    { "Micro SMG", "weaponspec_smg_micro_default", "LO_MISSION_DEFAULT_SMG_MICRO" },
    { "Tactical SMG", "weaponspec_smg_tactical_default", "LO_MISSION_DEFAULT_SMG_TACTICAL" },
    { "Compact SMG", "weaponspec_smg_compact_default", "LO_CLB_TOWER_GUARD_02" },
    { "Compact SMG, short", "weaponspec_smg_compact_short", nullptr },
    { "Machine pistol", "weaponspec_smg_machine_default", "LO_CLB_DEAL_MARCEL" },
    { "Heavy SMG", "weaponspec_smg_heavy_default", "LO_CLB_DEAL_DRUGTESTER" },
    { "Combat PDW", "weaponspec_smg_combatpdw_default", "LO_IE_POLCC_SMG" },
    { "Assault SMG", "weaponspec_smg_assault_default", nullptr },
};

static const weapon_entry g_weapons_rifles[] =
{
    { "Assault rifle", "weaponspec_autorifle_assault_default", "LO_MISSION_DEFAULT_ASSAULT" },
    { "Assault rifle, short", "weaponspec_autorifle_assault_short", nullptr },
    { "Carbine rifle", "weaponspec_autorifle_carbine_default", "LO_MISSION_DEFAULT_CARBINE" },
    { "Bullpup rifle", "weaponspec_autorifle_bullpup_default", "LO_MISSION_DEFAULT_BULLPUP_RIFLE" },
    { "Battle rifle", "weaponspec_autorifle_battle_default", "LO_BIL_CONFR_ERJON" },
    { "Special rifle", "weaponspec_autorifle_special_default", "LO_AG_TSS_DOMINI_SMG" },
};

static const weapon_entry g_weapons_tactical_rifles[] =
{
    { "Tactical carbine", "weaponspec_tacrifle_carbine_default", nullptr },
    { "Sporting rifle", "weaponspec_tacrifle_sporting_default", nullptr },
    { "Marksman rifle", "weaponspec_tacrifle_marksman_default", nullptr },
    { "Marksman rifle, advanced", "weaponspec_tacrifle_marksman_adv", nullptr },
    { "Hunting rifle", "weaponspec_tacrifle_hunting_default", nullptr },
};

static const weapon_entry g_weapons_shotguns[] =
{
    { "Pump shotgun", "weaponspec_shotgun_pumpaction_default", "LO_MISSION_DEFAULT_SHOTGUN_PUMP" },
    { "Pump shotgun, short", "weaponspec_shotgun_pumpaction_short", nullptr },
    { "Double barrel shotgun", "weaponspec_shotgun_double_default", "LO_MISSION_DEFAULT_SHOTGUN_DOUBLE" },
    { "Double barrel shotgun, short", "weaponspec_shotgun_double_short", nullptr },
    { "Semi auto shotgun", "weaponspec_shotgun_semiauto_default", "LO_GANG_M7_GUN2H_SHOTGUN_EQUIPPED" },
    { "Semi auto shotgun, short", "weaponspec_shotgun_semiauto_short", nullptr },
    { "Auto shotgun", "weaponspec_shotgun_auto_default", "LO_BIL_MTL_SHOTGUN_MINIBOSS" },
    { "Combat shotgun", "weaponspec_shotgun_combat_default", "LO_AIR_TRUCK_NATE" },
    { "Assault shotgun", "weaponspec_shotgun_assault_default", "LO_AG_TSS_COMBAT_SHOTGUN" },
    { "Sawed off shotgun", "weaponspec_shotgun_sbs_default", nullptr },
    { "Sawed off shotgun, short", "weaponspec_shotgun_sbs_short", nullptr },
};

static const weapon_entry g_weapons_snipers[] =
{
    { "Country sniper", "weaponspec_sniper_country_default", "LO_GANG_FINALCHAPTER_GUN2H_SNIPER_EQUIPPED" },
    { "Service sniper", "weaponspec_sniper_service_default", "LO_NOOSE_SNIPER" },
    { "Hunter sniper", "weaponspec_sniper_hunter_default", "LO_GANG_KOLT_GUN2H_SNIPER_EQUIPPED" },
    { "Hunter sniper, advanced", "weaponspec_sniper_hunter_adv", nullptr },
    { "Heavy sniper", "weaponspec_sniper_heavy_default", nullptr },
};

static const weapon_entry g_weapons_heavy[] =
{
    { "GPMG", "weaponspec_heavy_gpmg_default", "LO_AG_TSS_HEAVYMG" },
    { "Combat MG", "weaponspec_heavy_combatmg_default", "LO_COA_SHIP_VINNY" },
    { "Grenade launcher", "weaponspec_launched_grenade_default", "LO_ANIM_GRENADE_LAUNCHER" },
    { "Compact grenade launcher", "weaponspec_launched_compactgl_default", "LO_ANIM_COMPACTGL" },
    { "RPG", "weaponspec_launched_rpg_default", "LO_COA_RAID_RPG" },
};

static const weapon_entry g_weapons_thrown[] =
{
    { "Grenade", "weaponspec_thrown_grenade_default", nullptr },
    { "Sticky bomb", "weaponspec_thrown_bomb_default", nullptr },
    { "Molotov", "weaponspec_thrown_molotov_default", nullptr },
    { "Flashbang", "weaponspec_thrown_flashbang_default", "LO_SWAT" },
};

static const weapon_entry g_weapons_melee[] =
{
    { "Knife", "weaponspec_melee_knife_default", nullptr },
    { "Switchblade", "weaponspec_melee_switchblade_default", nullptr },
    { "Switchblade knife", "weaponspec_melee_knife_switchblade", nullptr },
    { "Baseball bat", "weaponspec_melee_bat_default", "LO_MELEE_BAT" },
    { "Knuckle dusters", "weaponspec_melee_knuckle_default", "LO_CLB_PARTY_BUSH_KNUCKLES" },
    { "Machete", "weaponspec_melee_machete_default", "LO_AG_TSS_MACHETE" },
    { "Pool cue", "weaponspec_melee_poolcue_default", "LO_BEAT_EM_UP_ENEMY_POOLCUE_EQUIPPED" },
    { "Pipe wrench", "weaponspec_melee_pipewrench_default", "LO_CLB_DEAL_WRENCH" },
    { "Hammer", "weaponspec_melee_hammer_default", "LO_HAMMER_LADY" },
    { "Golf club", "weaponspec_melee_golfclub_default", "LO_BEAT_EM_UP_ENEMY_GOLF_EQUIPPED" },
    { "Spade", "weaponspec_melee_spade_01a", nullptr },
};

static const weapon_entry g_weapons_tools[] =
{
    { "Metal detector", "weaponspec_tool_detector_default", nullptr },
};

static const weapon_category g_weapon_categories[] =
{
    { "PISTOLS", "Pistols", g_weapons_pistols, 8 },
    { "REVOLVERS", "Revolvers", g_weapons_revolvers, 5 },
    { "SMGS", "SMGs", g_weapons_smgs, 8 },
    { "RIFLES", "Rifles", g_weapons_rifles, 6 },
    { "TACTICAL RIFLES", "Tactical rifles", g_weapons_tactical_rifles, 5 },
    { "SHOTGUNS", "Shotguns", g_weapons_shotguns, 11 },
    { "SNIPERS", "Snipers", g_weapons_snipers, 5 },
    { "HEAVY", "Heavy", g_weapons_heavy, 5 },
    { "THROWN", "Thrown", g_weapons_thrown, 4 },
    { "MELEE", "Melee", g_weapons_melee, 11 },
    { "TOOLS", "Tools", g_weapons_tools, 1 },
};

static const int32_t g_weapon_category_count = 11;