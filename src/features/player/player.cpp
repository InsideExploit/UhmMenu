#include <Windows.h>
#include <Xinput.h>

#include <cmath>
#include <cstdio>

#include "player.hpp"
#include "utils/console/console.hpp"
#include "utils/draw/draw.hpp"
#include "utils/gamepad/gamepad.hpp"
#include "utils/hash/hash.hpp"

#define SUPER_JUMP_UP 16.0f
#define SUPER_JUMP_FORWARD 10.0f
#define SUPER_JUMP_GRAVITY 9.8f
#define SUPER_JUMP_MAX_SECONDS 8.0f
#define SUPER_JUMP_LAND_HEIGHT 0.6f
#define SPEED_STEP 0.5f
#define OPACITY_STEP 25
#define FAST_REGEN_RATE 10.0f
#define DRUNK_LEVEL 1.0f
#define BREATH_UNLIMITED 100000.0f
#define BREATH_DEFAULT 60.0f
#define NOCLIP_BASE_SPEED 10.0f
#define NOCLIP_BOOST 3.0f
#define FORCEFIELD_RADIUS 8.0f
#define FORCEFIELD_STRENGTH 30.0f
#define FORCEFIELD_INTERVAL 10
#define NEARBY_CAPACITY 24
#define DEG_TO_RAD 0.0174532925f
#define CAM_UNIT_SAMPLES 30

// bits of SET_ENTITY_PROOFS, same order as gta v
#define PROOF_BULLET 1
#define PROOF_FIRE 2
#define PROOF_EXPLOSION 4
#define PROOF_COLLISION 8
#define PROOF_MELEE 16
#define PROOF_DROWN 128

player& player::get()
{
    static player instance;
    return instance;
}

bool player::init()
{
    return true;
}

void player::shutdown()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable)
        return;

    entity_ref target = ped();
    if (!target.valid())
        return;

    // leave the ped in a sane state when the menu unloads
    if (m_god_mode_applied)
        invoker.call_void(native_id::set_entity_invincible, target, false);

    if (m_fast_regen_applied)
        invoker.call_void(native_id::set_player_health_recharge_multiplier, invoker.call<int32_t>(native_id::get_player_index), 1.0f);

    if (m_never_wanted_applied)
        invoker.call_void(native_id::set_disable_player_wanted_level, target, false);

    if (m_police_ignore_applied)
        invoker.call_void(native_id::set_police_ignore_player, target, false);

    if (m_everyone_ignore_applied)
        invoker.call_void(native_id::set_everyone_ignore_player, target, false);

    if (m_invisible_applied)
        invoker.call_void(native_id::set_entity_visible, target, true);

    if (m_opacity_applied != 10)
        invoker.call_void(native_id::reset_entity_alpha, target);

    if (!m_ragdoll_applied)
        invoker.call_void(native_id::set_ped_can_ragdoll, target, true);

    if (m_noclip_applied)
        invoker.call_void(native_id::freeze_entity_position, target, false);

    if (m_no_collision_applied || m_noclip_applied)
        invoker.call_void(native_id::set_entity_collision, target, true, false, false);

    if (m_no_gravity_applied)
        invoker.call_void(native_id::set_ped_gravity, target, true);

    if (m_drunk_applied)
        invoker.call_void(native_id::set_ped_drunkness, target, false, 0.0f);

    if (m_unlimited_breath_applied)
        invoker.call_void(native_id::set_ped_max_time_underwater, target, BREATH_DEFAULT);

    if (m_proofs_applied != 0)
        invoker.call_void(native_id::set_entity_proofs, target, 0, false);

    if (m_move_rate_applied)
        invoker.call_void(native_id::set_ped_move_rate_override, target, 1.0f);
}

entity_ref player::ped()
{
    return natives::get().call<entity_ref>(native_id::player_ped_id);
}

void player::log_identity(entity_ref target)
{
    if (m_identity_logged)
        return;

    natives& invoker = natives::get();

    uint64_t model = invoker.call<uint64_t>(native_id::get_entity_model, target);
    entity_ref perschar = invoker.call<entity_ref>(native_id::get_perschar_index_from_ped_index, target);

    int32_t character = 0;
    if (perschar.valid())
        character = invoker.call<int32_t>(native_id::get_perschar_character_hash, perschar);

    const char* names[] = { "JASON", "LUCIA", "jason_duval", "lucia_caminos", "PLAYER_JASON", "PLAYER_LUCIA" };
    const char* match = "unknown";

    for (const char* name : names)
    {
        if (joaat(name) == static_cast<uint32_t>(character))
            match = name;
    }

    console::get().log(log_level::info, "player identity");
    console::get().field("model hash", "0x%llX", model);
    console::get().field("character", "0x%08X (%s)", character, match);

    m_identity_logged = true;
}

int32_t player::proofs_bitset() const
{
    int32_t bits = 0;

    if (m_proof_bullet)
        bits |= PROOF_BULLET;

    if (m_proof_fire)
        bits |= PROOF_FIRE;

    if (m_proof_explosion)
        bits |= PROOF_EXPLOSION;

    if (m_proof_collision)
        bits |= PROOF_COLLISION;

    if (m_proof_melee)
        bits |= PROOF_MELEE;

    if (m_proof_drown)
        bits |= PROOF_DROWN;

    return bits;
}

void player::tick()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    log_identity(target);

    if (m_original_model == 0)
        m_original_model = invoker.call<uint64_t>(native_id::get_entity_model, target);

    if (m_pending_model != 0 && invoker.call<bool>(native_id::has_model_loaded, m_pending_model))
    {
        int32_t index = invoker.call<int32_t>(native_id::get_player_index);
        invoker.call_void(native_id::set_player_model, index, m_pending_model, true);
        invoker.call_void(native_id::set_model_as_no_longer_needed, m_pending_model);
        m_pending_model = 0;
        return;
    }

    if (m_god_mode != m_god_mode_applied)
    {
        invoker.call_void(native_id::set_entity_invincible, target, m_god_mode);
        m_god_mode_applied = m_god_mode;
    }

    if (m_god_mode || m_auto_heal)
    {
        int32_t health = invoker.call<int32_t>(native_id::get_entity_health, target);
        int32_t max_health = invoker.call<int32_t>(native_id::get_ped_max_health, target);

        if (health < max_health)
            invoker.call_void(native_id::set_entity_health, target, max_health, entity_ref {}, false, false);
    }

    if (m_fast_regen != m_fast_regen_applied)
    {
        int32_t index = invoker.call<int32_t>(native_id::get_player_index);
        invoker.call_void(native_id::set_player_health_recharge_multiplier, index, m_fast_regen ? FAST_REGEN_RATE : 1.0f);
        m_fast_regen_applied = m_fast_regen;
    }

    if (m_never_wanted != m_never_wanted_applied)
    {
        invoker.call_void(native_id::set_disable_player_wanted_level, target, m_never_wanted);
        m_never_wanted_applied = m_never_wanted;
    }

    if (m_never_wanted)
    {
        int32_t level = invoker.call<int32_t>(native_id::get_player_wanted_level, target);
        if (level > 0)
            invoker.call_void(native_id::clear_player_wanted_level, target);
    }
    else if (m_lock_wanted)
    {
        int32_t level = invoker.call<int32_t>(native_id::get_player_wanted_level, target);

        if (level > m_wanted_level)
            invoker.call_void(native_id::clear_player_wanted_level, target);

        if (level != m_wanted_level && m_wanted_level > 0)
            invoker.call_void(native_id::raise_player_wanted_level, target, m_wanted_level);
    }

    if (m_police_ignore != m_police_ignore_applied)
    {
        invoker.call_void(native_id::set_police_ignore_player, target, m_police_ignore);
        m_police_ignore_applied = m_police_ignore;
    }

    if (m_everyone_ignore != m_everyone_ignore_applied)
    {
        invoker.call_void(native_id::set_everyone_ignore_player, target, m_everyone_ignore);
        m_everyone_ignore_applied = m_everyone_ignore;
    }

    if (m_super_jump)
    {
        bool jumping = invoker.call<bool>(native_id::is_ped_jumping, target);

        if (jumping && !m_was_jumping && !m_jump_active)
        {
            vector3 forward = invoker.call<vector3>(native_id::get_entity_forward_vector, target);
            m_jump_velocity = { forward.x * SUPER_JUMP_FORWARD, forward.y * SUPER_JUMP_FORWARD, SUPER_JUMP_UP, 0.0f };
            m_jump_active = true;
            m_jump_time = 0.0f;
        }

        m_was_jumping = jumping;
    }

    // the jump animation ends after a moment and the engine drops the ped, so the arc is driven
    // by hand: the vertical speed loses gravity every frame until the ped is back near the ground
    if (m_jump_active)
    {
        float frame_time = invoker.call<float>(native_id::get_frame_time);
        if (frame_time <= 0.0f || frame_time > 0.1f)
            frame_time = 1.0f / 60.0f;

        m_jump_time += frame_time;
        m_jump_velocity.z -= SUPER_JUMP_GRAVITY * frame_time;

        float height = invoker.call<float>(native_id::get_entity_height_above_ground, target, true);
        bool landed = m_jump_velocity.z < 0.0f && height < SUPER_JUMP_LAND_HEIGHT;

        if (landed || m_jump_time > SUPER_JUMP_MAX_SECONDS || !m_super_jump)
            m_jump_active = false;
        else
            invoker.call_void(native_id::set_entity_velocity, target, m_jump_velocity);
    }

    // slider 1 is the stock rate, each step above adds half the stock speed
    bool swimming = invoker.call<bool>(native_id::is_ped_swimming, target);
    int32_t speed_steps = swimming ? m_swim_speed : m_run_speed;
    float move_rate = 1.0f + static_cast<float>(speed_steps - 1) * SPEED_STEP;

    if (move_rate != 1.0f)
    {
        invoker.call_void(native_id::set_ped_move_rate_override, target, move_rate);
        m_move_rate_applied = true;
    }
    else if (m_move_rate_applied)
    {
        invoker.call_void(native_id::set_ped_move_rate_override, target, 1.0f);
        m_move_rate_applied = false;
    }

    if (m_invisible != m_invisible_applied)
    {
        invoker.call_void(native_id::set_entity_visible, target, !m_invisible);
        m_invisible_applied = m_invisible;
    }

    if (m_opacity != m_opacity_applied)
    {
        if (m_opacity >= 10)
            invoker.call_void(native_id::reset_entity_alpha, target);
        else
            invoker.call_void(native_id::set_entity_alpha, target, m_opacity * OPACITY_STEP, false);

        m_opacity_applied = m_opacity;
    }

    if (m_unlimited_stamina)
        invoker.call_void(native_id::reset_ped_stamina, target);

    if (m_unlimited_special)
        invoker.call_void(native_id::charge_special_ability, target, 0, 1.0f, true, false);

    if (m_unlimited_breath != m_unlimited_breath_applied)
    {
        invoker.call_void(native_id::set_ped_max_time_underwater, target, m_unlimited_breath ? BREATH_UNLIMITED : BREATH_DEFAULT);
        m_unlimited_breath_applied = m_unlimited_breath;
    }

    if (m_ragdoll != m_ragdoll_applied)
    {
        invoker.call_void(native_id::set_ped_can_ragdoll, target, m_ragdoll);
        m_ragdoll_applied = m_ragdoll;
    }

    if (m_no_collision != m_no_collision_applied && !m_noclip)
    {
        invoker.call_void(native_id::set_entity_collision, target, !m_no_collision, false, false);
        m_no_collision_applied = m_no_collision;
    }

    if (m_no_gravity != m_no_gravity_applied)
    {
        invoker.call_void(native_id::set_ped_gravity, target, !m_no_gravity);
        m_no_gravity_applied = m_no_gravity;
    }

    if (m_drunk != m_drunk_applied)
    {
        invoker.call_void(native_id::set_ped_drunkness, target, m_drunk, m_drunk ? DRUNK_LEVEL : 0.0f);
        m_drunk_applied = m_drunk;
    }

    int32_t proofs = proofs_bitset();
    if (proofs != m_proofs_applied)
    {
        invoker.call_void(native_id::set_entity_proofs, target, proofs, false);
        m_proofs_applied = proofs;
    }

    tick_noclip(target);

    if (m_forcefield)
        tick_forcefield(target);
}

// free flight: the ped (or its vehicle) follows the camera, left stick / wasd move, triggers / space and ctrl climb and dive
void player::tick_noclip(entity_ref target)
{
    natives& invoker = natives::get();

    bool in_vehicle = invoker.call<bool>(native_id::is_ped_in_any_vehicle, target, false, false, false);
    entity_ref subject = target;

    if (in_vehicle)
    {
        entity_ref vehicle = invoker.call<entity_ref>(native_id::get_vehicle_ped_is_using, target, false);
        if (vehicle.valid())
            subject = vehicle;
    }

    if (m_noclip != m_noclip_applied)
    {
        invoker.call_void(native_id::freeze_entity_position, subject, m_noclip);
        invoker.call_void(native_id::set_entity_collision, subject, !m_noclip, false, false);

        if (!m_noclip)
        {
            invoker.call_void(native_id::set_entity_velocity, subject, vector3 {});
            invoker.call_void(native_id::set_entity_collision, target, !m_no_collision, false, false);
            m_no_collision_applied = m_no_collision;
        }

        m_noclip_applied = m_noclip;
    }

    if (!m_noclip)
        return;

    gamepad& pad = gamepad::get();

    float forward_input = pad.left_y();
    float strafe_input = pad.left_x();
    float climb_input = pad.right_trigger() - pad.left_trigger();
    bool boost = pad.down(XINPUT_GAMEPAD_LEFT_THUMB);

    if (GetAsyncKeyState('W') & 0x8000)
        forward_input = 1.0f;

    if (GetAsyncKeyState('S') & 0x8000)
        forward_input = -1.0f;

    if (GetAsyncKeyState('D') & 0x8000)
        strafe_input = 1.0f;

    if (GetAsyncKeyState('A') & 0x8000)
        strafe_input = -1.0f;

    if (GetAsyncKeyState(VK_SPACE) & 0x8000)
        climb_input = 1.0f;

    if (GetAsyncKeyState(VK_LCONTROL) & 0x8000)
        climb_input = -1.0f;

    if (GetAsyncKeyState(VK_LSHIFT) & 0x8000)
        boost = true;

    vector3 forward {};
    vector3 right {};
    float heading = 0.0f;
    camera_axes(subject, forward, right, heading);

    float frame_time = invoker.call<float>(native_id::get_frame_time);
    if (frame_time <= 0.0f || frame_time > 0.5f)
        frame_time = 1.0f / 60.0f;

    float speed = NOCLIP_BASE_SPEED * static_cast<float>(m_noclip_speed) * (boost ? NOCLIP_BOOST : 1.0f) * frame_time;

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, subject, true);
    position.x += (forward.x * forward_input + right.x * strafe_input) * speed;
    position.y += (forward.y * forward_input + right.y * strafe_input) * speed;
    position.z += (forward.z * forward_input + climb_input) * speed;
    position.pad = 0.0f;

    invoker.call_void(native_id::set_entity_coords_no_offset, subject, position, false, false, false, 0.0f);

    if (forward_input != 0.0f || strafe_input != 0.0f)
        invoker.call_void(native_id::set_entity_heading, subject, heading);
}

// forward and right of the gameplay camera. the build may hand the rotation back in degrees or
// radians, so on the first calls both readings are compared against the camera to ped direction
void player::camera_axes(entity_ref subject, vector3& forward, vector3& right, float& heading)
{
    natives& invoker = natives::get();

    vector3 rotation = invoker.call<vector3>(native_id::get_gameplay_cam_rot, 2);

    if (m_cam_units_checked < CAM_UNIT_SAMPLES)
    {
        vector3 cam = invoker.call<vector3>(native_id::get_gameplay_cam_coord);
        vector3 position = invoker.call<vector3>(native_id::get_entity_coords, subject, true);

        float dx = position.x - cam.x;
        float dy = position.y - cam.y;
        float planar = sqrtf(dx * dx + dy * dy);

        // only a third person view puts the camera clearly behind the ped
        if (planar > 1.0f)
        {
            float observed = atan2f(-dx, dy);
            float as_degrees = rotation.z * DEG_TO_RAD;
            float as_radians = rotation.z;

            float error_degrees = fabsf(atan2f(sinf(as_degrees - observed), cosf(as_degrees - observed)));
            float error_radians = fabsf(atan2f(sinf(as_radians - observed), cosf(as_radians - observed)));

            if (error_radians < error_degrees)
                m_cam_radian_votes++;

            m_cam_units_checked++;

            if (m_cam_units_checked == CAM_UNIT_SAMPLES)
            {
                m_cam_in_radians = m_cam_radian_votes * 2 > CAM_UNIT_SAMPLES;
            }
        }
    }

    float scale = m_cam_in_radians ? 1.0f : DEG_TO_RAD;
    float pitch = rotation.x * scale;
    float yaw = rotation.z * scale;

    forward = { -sinf(yaw) * cosf(pitch), cosf(yaw) * cosf(pitch), sinf(pitch), 0.0f };
    right = { cosf(yaw), sinf(yaw), 0.0f, 0.0f };
    heading = m_cam_in_radians ? rotation.z / DEG_TO_RAD : rotation.z;
}

// reads one of the GET_PED_NEARBY natives into out, returns how many valid entities it holds
int32_t player::nearby(native_id id, entity_ref target, entity_ref* out, int32_t capacity)
{
    natives& invoker = natives::get();

    // cell 0 carries the capacity in, every entry after it is a two cell entity reference
    uint64_t buffer[1 + NEARBY_CAPACITY * 2] {};
    buffer[0] = static_cast<uint64_t>(capacity);

    if (id == native_id::get_ped_nearby_peds)
        invoker.call_void(id, target, buffer, -1);
    else
        invoker.call_void(id, target, buffer);

    int32_t count = 0;

    for (int32_t index = 0; index < capacity; ++index)
    {
        entity_ref candidate;
        candidate.m_low = buffer[1 + index * 2];
        candidate.m_high = buffer[2 + index * 2];

        if (!candidate.valid() || !invoker.call<bool>(native_id::does_entity_exist, candidate))
            break;

        out[count++] = candidate;
    }

    return count;
}

void player::tick_forcefield(entity_ref target)
{
    natives& invoker = natives::get();

    if (++m_forcefield_frame % FORCEFIELD_INTERVAL != 0)
        return;

    vector3 origin = invoker.call<vector3>(native_id::get_entity_coords, target, true);

    entity_ref found[NEARBY_CAPACITY * 2];
    int32_t count = nearby(native_id::get_ped_nearby_peds, target, found, NEARBY_CAPACITY);
    count += nearby(native_id::get_ped_nearby_vehicles, target, found + count, NEARBY_CAPACITY);

    for (int32_t index = 0; index < count; ++index)
    {
        vector3 position = invoker.call<vector3>(native_id::get_entity_coords, found[index], true);

        float dx = position.x - origin.x;
        float dy = position.y - origin.y;
        float dz = position.z - origin.z;
        float distance = sqrtf(dx * dx + dy * dy + dz * dz);

        if (distance < 0.1f || distance > FORCEFIELD_RADIUS)
            continue;

        float scale = FORCEFIELD_STRENGTH / distance;
        vector3 force = { dx * scale, dy * scale, 4.0f + dz * scale, 0.0f };

        // force type 1 is an impulse, applied in world space at the center of mass
        invoker.call_void(native_id::apply_force_to_entity_center_of_mass, found[index], 1, force, false, false, true, true);
    }
}

void player::push_everything_away()
{
    entity_ref target = ped();
    if (!target.valid())
        return;

    m_forcefield_frame = FORCEFIELD_INTERVAL - 1;
    tick_forcefield(target);
}

void player::draw_info()
{
    if (!m_show_info)
        return;

    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, target, true);
    float heading = invoker.call<float>(native_id::get_entity_heading, target);
    int32_t health = invoker.call<int32_t>(native_id::get_entity_health, target);
    int32_t max_health = invoker.call<int32_t>(native_id::get_ped_max_health, target);
    float speed = invoker.call<float>(native_id::get_entity_speed, target);
    float above_ground = invoker.call<float>(native_id::get_entity_height_above_ground, target, true);
    int32_t wanted = invoker.call<int32_t>(native_id::get_player_wanted_level, target);

    const char* lines_label[] = { "Position", "Heading", "Health", "Speed", "Height", "Wanted" };
    char lines_value[6][48];

    snprintf(lines_value[0], sizeof(lines_value[0]), "%.1f  %.1f  %.1f", position.x, position.y, position.z);
    snprintf(lines_value[1], sizeof(lines_value[1]), "%.1f", heading);
    snprintf(lines_value[2], sizeof(lines_value[2]), "%d / %d", health, max_health);
    snprintf(lines_value[3], sizeof(lines_value[3]), "%.1f m/s  (%.0f km/h)", speed, speed * 3.6f);
    snprintf(lines_value[4], sizeof(lines_value[4]), "%.1f m", above_ground);
    snprintf(lines_value[5], sizeof(lines_value[5]), "%d", wanted);

    draw& painter = draw::get();

    float x = 0.70f;
    float y = 0.08f;
    float width = 0.27f;
    float row = 0.028f;
    float pad = 0.006f;
    float text_height = row * 0.7f;
    int count = 6;

    painter.rect(x, y, width, row, { 200, 20, 30, 240 });
    painter.text("PLAYER INFO", x + pad, y + (row - text_height) * 0.5f, text_height, { 255, 255, 255, 255 });
    painter.rect(x, y + row, width, row * count, { 0, 0, 0, 170 });

    for (int index = 0; index < count; ++index)
    {
        float line_y = y + row * (index + 1) + (row - text_height) * 0.5f;
        painter.text(lines_label[index], x + pad, line_y, text_height, { 200, 200, 200, 255 });
        painter.text(lines_value[index], x + width - pad, line_y, text_height, { 255, 255, 255, 255 }, text_align::right);
    }
}

void player::heal()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    if (invoker.call<bool>(native_id::is_entity_dead, target))
        invoker.call_void(native_id::resurrect_ped, target);

    int32_t max_health = invoker.call<int32_t>(native_id::get_ped_max_health, target);
    if (max_health <= 0)
        max_health = 200;

    invoker.call_void(native_id::set_entity_health, target, max_health, entity_ref {}, false, false);
}

void player::suicide()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    if (m_god_mode)
    {
        m_god_mode = false;
        invoker.call_void(native_id::set_entity_invincible, target, false);
        m_god_mode_applied = false;
    }

    invoker.call_void(native_id::set_entity_health, target, 0, entity_ref {}, false, false);
}

void player::clean()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    invoker.call_void(native_id::clear_ped_blood_damage, target);
    invoker.call_void(native_id::clear_ped_wetness, target);
    invoker.call_void(native_id::clear_ped_env_dirt, target);
}

void player::clear_tasks()
{
    entity_ref target = ped();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::clear_ped_tasks, target, false, false);
}

void player::fill_special()
{
    entity_ref target = ped();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::charge_special_ability, target, 0, 1.0f, true, false);
}

void player::max_wanted()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    invoker.call_void(native_id::raise_player_wanted_level, target, 5);
}

void player::set_wanted()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    invoker.call_void(native_id::clear_player_wanted_level, target);

    if (m_wanted_level > 0)
        invoker.call_void(native_id::raise_player_wanted_level, target, m_wanted_level);
}

void player::clear_wanted()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    invoker.call_void(native_id::clear_player_wanted_level, target);
}

// makes every witness and law faction forget the player: no suspect status, no reports, no stars
void player::clear_suspects()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    bool witnesses = invoker.call<bool>(native_id::are_witnesses_active, target);

    // faction 0 means every faction in both natives
    invoker.call_void(native_id::absolve_ped_from_witnesses, target, 0, true);
    invoker.call_void(native_id::clear_ped_law_records_for_faction, target, 0, true, true);
    invoker.call_void(native_id::cancel_all_police_reports);
    invoker.call_void(native_id::clear_player_wanted_level, target);
}

void player::config_flag_on()
{
    entity_ref target = ped();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::set_ped_config_flag, target, m_config_flag, true);
}

void player::config_flag_off()
{
    entity_ref target = ped();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::set_ped_config_flag, target, m_config_flag, false);
}

bool player::change_model(uint64_t model)
{
    natives& invoker = natives::get();

    if (model == 0)
        return false;

    if (!invoker.call<bool>(native_id::is_model_in_cdimage, model) || !invoker.call<bool>(native_id::is_model_a_ped, model))
    {
        console::get().log(log_level::warn, "model 0x%llX is not a streamable ped model", model);
        return false;
    }

    invoker.call_void(native_id::request_model, model, true);
    m_pending_model = model;

    return true;
}

void player::use_nearest_ped_model()
{
    natives& invoker = natives::get();

    entity_ref target = ped();
    if (!target.valid())
        return;

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, target, true);

    entity_ref nearest {};
    bool found = invoker.call<bool>(native_id::get_closest_ped, position, 25.0f, true, true, &nearest, true, false, true, false);

    if (!found || !nearest.valid())
    {
        console::get().log(log_level::warn, "no ped nearby");
        return;
    }

    change_model(invoker.call<uint64_t>(native_id::get_entity_model, nearest));
}

void player::use_aimed_ped_model()
{
    natives& invoker = natives::get();

    int32_t index = invoker.call<int32_t>(native_id::get_player_index);

    entity_ref aimed {};
    bool found = invoker.call<bool>(native_id::get_entity_player_is_free_aiming_at, index, &aimed);

    if (!found || !aimed.valid())
    {
        console::get().log(log_level::warn, "aim at a ped first");
        return;
    }

    if (!invoker.call<bool>(native_id::is_entity_a_ped, aimed))
    {
        console::get().log(log_level::warn, "the aimed entity is not a ped");
        return;
    }

    change_model(invoker.call<uint64_t>(native_id::get_entity_model, aimed));
}

void player::restore_model()
{
    change_model(m_original_model);
}