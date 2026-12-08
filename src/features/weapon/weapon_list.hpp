#pragma once

#include <cstdint>

// weapon names follow the game's own naming: weaponspec_<class>_<model>_default,
// hashed with joaat. the loadout column is a ped loadout from the game data that
// holds exactly that weapon, used by the sync loadout native to hand it over
struct weapon_entry
{
    const char* m_label;
    const char* m_spec;
    const char* m_loadout;
};

static const weapon_entry g_weapons[] =
{
    { "Polymer pistol", "weaponspec_pistol_polymer_default", "LO_MISSION_DEFAULT_PISTOL" },
    { "Service pistol", "weaponspec_pistol_service_default", "LO_MISSION_DEFAULT_PISTOL_SERVICE" },
    { "Military pistol", "weaponspec_pistol_military_default", "LO_BIL_FINAL_JASON" },
    { "Tactical pistol", "weaponspec_pistol_tactical_default", "LO_MENDEZ" },
    { "Civilian pistol", "weaponspec_pistol_civilian_default", "LO_CLB_TOWER_S4S_PISTOL_PANTS" },
    { "Fifty cal pistol", "weaponspec_pistol_fiftycal_default", "LO_AG_TSS_SCAV_PISTOL" },
    { "Civilian revolver", "weaponspec_revolver_civilian_default", "LO_MISSION_DEFAULT_REVOLVER_CIVILIAN" },
    { "Compact revolver", "weaponspec_revolver_compact_default", "LO_MISSION_DEFAULT_REVOLVER_COMPACT" },
    { "Magnum revolver", "weaponspec_revolver_magnum_default", "LO_BIL_CONFR_GIORGIO" },
    { "Heavy revolver", "weaponspec_revolver_heavy_default", nullptr },
    { "Micro SMG", "weaponspec_smg_micro_default", "LO_MISSION_DEFAULT_SMG_MICRO" },
    { "Tactical SMG", "weaponspec_smg_tactical_default", "LO_MISSION_DEFAULT_SMG_TACTICAL" },
    { "Compact SMG", "weaponspec_smg_compact_default", "LO_CLB_TOWER_GUARD_02" },
    { "Machine pistol", "weaponspec_smg_machine_default", "LO_CLB_DEAL_MARCEL" },
    { "Heavy SMG", "weaponspec_smg_heavy_default", "LO_CLB_DEAL_DRUGTESTER" },
    { "Combat PDW", "weaponspec_smg_combatpdw_default", "LO_IE_POLCC_SMG" },
    { "Assault SMG", "weaponspec_smg_assault_default", nullptr },
    { "Assault rifle", "weaponspec_autorifle_assault_default", "LO_MISSION_DEFAULT_ASSAULT" },
    { "Carbine rifle", "weaponspec_autorifle_carbine_default", "LO_MISSION_DEFAULT_CARBINE" },
    { "Bullpup rifle", "weaponspec_autorifle_bullpup_default", "LO_MISSION_DEFAULT_BULLPUP_RIFLE" },
    { "Battle rifle", "weaponspec_autorifle_battle_default", "LO_BIL_CONFR_ERJON" },
    { "Special rifle", "weaponspec_autorifle_special_default", "LO_AG_TSS_DOMINI_SMG" },
    { "Sporting rifle", "weaponspec_tacrifle_sporting_default", nullptr },
    { "Marksman rifle", "weaponspec_tacrifle_marksman_default", nullptr },
    { "Hunting rifle", "weaponspec_tacrifle_hunting_default", nullptr },
    { "Pump shotgun", "weaponspec_shotgun_pumpaction_default", "LO_MISSION_DEFAULT_SHOTGUN_PUMP" },
    { "Double barrel shotgun", "weaponspec_shotgun_double_default", "LO_MISSION_DEFAULT_SHOTGUN_DOUBLE" },
    { "Semi auto shotgun", "weaponspec_shotgun_semiauto_default", "LO_GANG_M7_GUN2H_SHOTGUN_EQUIPPED" },
    { "Auto shotgun", "weaponspec_shotgun_auto_default", "LO_BIL_MTL_SHOTGUN_MINIBOSS" },
    { "Combat shotgun", "weaponspec_shotgun_combat_default", "LO_AIR_TRUCK_NATE" },
    { "Assault shotgun", "weaponspec_shotgun_assault_default", "LO_AG_TSS_COMBAT_SHOTGUN" },
    { "Sawed off shotgun", "weaponspec_shotgun_sbs_default", nullptr },
    { "Country sniper", "weaponspec_sniper_country_default", "LO_GANG_FINALCHAPTER_GUN2H_SNIPER_EQUIPPED" },
    { "Service sniper", "weaponspec_sniper_service_default", "LO_NOOSE_SNIPER" },
    { "Hunter sniper", "weaponspec_sniper_hunter_default", "LO_GANG_KOLT_GUN2H_SNIPER_EQUIPPED" },
    { "Heavy sniper", "weaponspec_sniper_heavy_default", nullptr },
    { "GPMG", "weaponspec_heavy_gpmg_default", "LO_AG_TSS_HEAVYMG" },
    { "Combat MG", "weaponspec_heavy_combatmg_default", "LO_COA_SHIP_VINNY" },
    { "Grenade launcher", "weaponspec_launched_grenade_default", "LO_ANIM_GRENADE_LAUNCHER" },
    { "Compact grenade launcher", "weaponspec_launched_compactgl_default", "LO_ANIM_COMPACTGL" },
    { "RPG", "weaponspec_launched_rpg_default", "LO_COA_RAID_RPG" },
    { "Speargun", "weaponspec_launched_speargun_default", "LO_ANIM_SPEARGUN" },
    { "Stun gun", "weaponspec_special_stungun_default", "LO_SECURITY_GUARD_NON_LETHAL" },
    { "Grenade", "weaponspec_thrown_grenade_default", nullptr },
    { "Sticky bomb", "weaponspec_thrown_bomb_default", nullptr },
    { "Molotov", "weaponspec_thrown_molotov_default", nullptr },
    { "Flashbang", "weaponspec_thrown_flashbang_default", "LO_SWAT" },
    { "Knife", "weaponspec_melee_knife_default", "fists_or_knife" },
    { "Baseball bat", "weaponspec_melee_bat_default", "LO_MELEE_BAT" },
    { "Club", "weaponspec_melee_club_default", "LO_AG_TSS_DOMINI_BAT" },
    { "Knuckle dusters", "weaponspec_melee_knuckle_default", "LO_CLB_PARTY_BUSH_KNUCKLES" },
    { "Machete", "weaponspec_melee_machete_default", "LO_AG_TSS_MACHETE" },
    { "Pool cue", "weaponspec_melee_poolcue_default", "LO_BEAT_EM_UP_ENEMY_POOLCUE_EQUIPPED" },
    { "Wrench", "weaponspec_melee_wrench_default", "LO_CLB_DEAL_WRENCH" },
    { "Hammer", "weaponspec_melee_hammer_default", "LO_HAMMER_LADY" },
    { "Sledgehammer", "weaponspec_melee_sledgehammer_default", nullptr },
    { "Crowbar", "weaponspec_melee_crowbar_default", nullptr },
    { "Baton", "weaponspec_melee_baton_default", nullptr },
    { "Golf club", "weaponspec_sports_golf_driver_default", "LO_BEAT_EM_UP_ENEMY_GOLF_EQUIPPED" },
    { "Binoculars", "weaponspec_tool_binoculars_default", "LO_COA_HELIS_BINOCULARS" },
    { "Flashlight", "weaponspec_tool_flashlight_default", "LO_GANG_FAP_SHOTGUN_DEFAULT" },
    { "Metal detector", "weaponspec_tool_detector_default", nullptr },
};

static constexpr int32_t g_weapon_count = static_cast<int32_t>(sizeof(g_weapons) / sizeof(g_weapons[0]));