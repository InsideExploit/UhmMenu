#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

class weapon
{
public:
    static weapon& get();

    bool init();
    void shutdown();

    // applies the ammo and impact toggles every script tick
    void tick();

    void refill_current();
    void drop_current();
    void remove_all_ammo();
    void holster();

    // the weapon list: give or equip the selected entry, give everything, strip everything
    void give_selected();
    void equip_selected();
    void give_all();
    void remove_all_weapons();

    static const char* describe_weapon(int32_t index);

    int32_t m_selected = 0;

    bool m_infinite_clip = false;
    bool m_infinite_ammo = false;
    bool m_explosive_ammo = false;
    bool m_fire_ammo = false;
    bool m_fire_blanks = false;
    bool m_damage_modifier = false;
    int32_t m_explosion_type = 0;
    int32_t m_damage_multiplier = 5;

private:
    weapon() = default;

    weapon(const weapon&) = delete;
    weapon& operator=(const weapon&) = delete;

    // casts a ray from the gameplay camera along its view; true when something was hit
    bool aim_hit(entity_ref ped, vector3& hit);

    uint64_t current_hash(entity_ref ped);

    bool m_infinite_clip_applied = false;
    bool m_fire_blanks_applied = false;
    bool m_damage_modifier_applied = false;
    int32_t m_damage_multiplier_applied = 0;
    bool m_was_shooting = false;
    uint32_t m_fire_frame = 0;
};