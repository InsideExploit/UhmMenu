#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

class player
{
public:
    static player& get();

    bool init();
    void shutdown();

    // runs every script tick while the menu is loaded, applies the toggles below
    void tick();

    // draws the info box when m_show_info is on; called from the menu after its own render
    void draw_info();

    entity_ref ped();

    void heal();
    void suicide();
    void clean();
    void clear_tasks();
    void fill_special();
    void push_everything_away();
    void max_wanted();
    void set_wanted();
    void clear_wanted();
    void clear_suspects();

    void config_flag_on();
    void config_flag_off();

    void use_nearest_ped_model();
    void use_aimed_ped_model();
    void restore_model();

    bool m_god_mode = false;
    bool m_auto_heal = false;
    bool m_fast_regen = false;
    bool m_never_wanted = false;
    bool m_lock_wanted = false;
    int32_t m_wanted_level = 0;
    bool m_police_ignore = false;
    bool m_everyone_ignore = false;
    bool m_super_jump = false;
    int32_t m_run_speed = 1;
    int32_t m_swim_speed = 1;
    bool m_unlimited_stamina = false;
    bool m_unlimited_special = false;
    bool m_unlimited_breath = false;
    bool m_ragdoll = true;
    bool m_no_collision = false;
    bool m_no_gravity = false;
    bool m_drunk = false;
    bool m_noclip = false;
    int32_t m_noclip_speed = 3;
    bool m_forcefield = false;
    bool m_invisible = false;
    int32_t m_opacity = 10;
    bool m_show_info = false;

    bool m_proof_bullet = false;
    bool m_proof_fire = false;
    bool m_proof_explosion = false;
    bool m_proof_collision = false;
    bool m_proof_melee = false;
    bool m_proof_drown = false;

    int32_t m_config_flag = 0;

private:
    player() = default;

    player(const player&) = delete;
    player& operator=(const player&) = delete;

    bool change_model(uint64_t model);
    void log_identity(entity_ref target);

    void tick_noclip(entity_ref target);
    void camera_axes(entity_ref subject, vector3& forward, vector3& right, float& heading);
    void tick_forcefield(entity_ref target);
    int32_t proofs_bitset() const;
    int32_t nearby(native_id id, entity_ref target, entity_ref* out, int32_t capacity);

    bool m_god_mode_applied = false;
    bool m_fast_regen_applied = false;
    bool m_never_wanted_applied = false;
    bool m_police_ignore_applied = false;
    bool m_everyone_ignore_applied = false;
    bool m_invisible_applied = false;
    int32_t m_opacity_applied = 10;
    bool m_ragdoll_applied = true;
    bool m_no_collision_applied = false;
    bool m_no_gravity_applied = false;
    bool m_drunk_applied = false;
    bool m_unlimited_breath_applied = false;
    bool m_noclip_applied = false;
    int32_t m_proofs_applied = 0;
    bool m_move_rate_applied = false;
    bool m_was_jumping = false;
    bool m_jump_active = false;
    float m_jump_time = 0.0f;
    vector3 m_jump_velocity {};
    int32_t m_cam_units_checked = 0;
    int32_t m_cam_radian_votes = 0;
    bool m_cam_in_radians = false;
    uint32_t m_forcefield_frame = 0;
    uint64_t m_original_model = 0;
    uint64_t m_pending_model = 0;
    bool m_identity_logged = false;
};