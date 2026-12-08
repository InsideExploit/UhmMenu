#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

struct weapon_entry;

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

    // hands the weapon over and puts it in the player's hands once the game has delivered it
    void give_and_equip(const weapon_entry& entry);
    void remove_all_weapons();

    inline bool busy() const
    {
        return m_equip_hash != 0;
    }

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

    // keeps asking for the pending weapon until it is in hand or the wait runs out
    void watch_equip(entity_ref ped);

    bool m_infinite_clip_applied = false;
    bool m_fire_blanks_applied = false;
    bool m_damage_modifier_applied = false;
    int32_t m_damage_multiplier_applied = 0;
    bool m_was_shooting = false;
    uint32_t m_fire_frame = 0;
    uint32_t m_equip_hash = 0;
    int32_t m_equip_waited = 0;
};