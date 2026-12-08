#include <cstdio>
#include <cstring>

#include "teleport.hpp"
#include "features/player/player.hpp"
#include "features/vehicle/vehicle.hpp"
#include "utils/console/console.hpp"

// a target further away than this is streamed in before the entity moves
#define FAR_DISTANCE 250.0f
#define LOAD_SCENE_RADIUS 200.0f
#define LOAD_SCENE_HEIGHT 30.0f
#define LOAD_WAIT_FRAMES 900
#define GROUND_PROBE_HEIGHT 1000.0f
#define GROUND_FALLBACK_HEIGHT 50.0f
#define GROUND_CLEARANCE 1.0f
#define SETTLE_WAIT_FRAMES 300
#define FORWARD_DISTANCE 10.0f

teleport& teleport::get()
{
    static teleport instance;
    return instance;
}

bool teleport::init()
{
    return true;
}

void teleport::shutdown()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable || !m_active)
        return;

    if (m_loading)
        invoker.call_void(native_id::new_load_scene_stop);
    else
        invoker.call_void(native_id::freeze_entity_position, m_entity, false);

    m_active = false;
    m_loading = false;
}

entity_ref teleport::subject()
{
    entity_ref car = vehicle::get().current();
    if (car.valid())
        return car;

    return player::get().ped();
}

void teleport::to_position(vector3 position, bool find_ground)
{
    natives& invoker = natives::get();

    if (m_active)
        return;

    entity_ref entity = subject();
    if (!entity.valid())
        return;

    m_entity = entity;
    m_in_vehicle = vehicle::get().current().valid();
    m_target = position;
    m_target.pad = 0.0f;
    m_find_ground = find_ground;
    m_waited = 0;
    m_active = true;

    vector3 current = invoker.call<vector3>(native_id::get_entity_coords, entity, true);
    float dx = m_target.x - current.x;
    float dy = m_target.y - current.y;
    bool far = find_ground || (dx * dx + dy * dy) > FAR_DISTANCE * FAR_DISTANCE;

    console::get().field("teleport", "%.1f %.1f %.1f%s%s", m_target.x, m_target.y, m_target.z, find_ground ? " (ground search)" : "", far ? " (streaming first)" : "");

    if (far)
        begin_loading();
    else
        place();
}

void teleport::begin_loading()
{
    natives& invoker = natives::get();

    vector3 center = m_target;
    if (m_find_ground)
        center.z = LOAD_SCENE_HEIGHT;

    bool started = invoker.call<bool>(native_id::new_load_scene_start_sphere, center, LOAD_SCENE_RADIUS, 0);
    console::get().field("load scene", "%s around %.1f %.1f %.1f", started ? "started" : "refused", center.x, center.y, center.z);

    m_loading = true;
}

void teleport::tick_loading()
{
    natives& invoker = natives::get();

    bool loaded = invoker.call<bool>(native_id::is_load_scene_loaded);

    if (!loaded && ++m_waited < LOAD_WAIT_FRAMES)
        return;

    console::get().field("load scene", "%s after %d frames", loaded ? "loaded" : "timed out", m_waited);

    if (m_find_ground)
    {
        vector3 probe = m_target;
        probe.z = GROUND_PROBE_HEIGHT;

        float ground = 0.0f;
        vector3 normal {};
        bool found = invoker.call<bool>(native_id::get_ground_z_and_normal_for_3d_coord, probe, &ground, &normal);

        if (found && ground > -1000.0f && ground < GROUND_PROBE_HEIGHT)
        {
            m_target.z = ground + GROUND_CLEARANCE;
            console::get().field("ground", "%.1f", ground);
        }
        else
        {
            m_target.z = GROUND_FALLBACK_HEIGHT;
            console::get().log(log_level::warn, "no ground found under %.1f %.1f, dropping you from %.0f meters", m_target.x, m_target.y, GROUND_FALLBACK_HEIGHT);
        }

        m_find_ground = false;
    }

    invoker.call_void(native_id::new_load_scene_stop);
    m_loading = false;
    m_waited = 0;

    place();
}

void teleport::place()
{
    natives& invoker = natives::get();

    invoker.call_void(native_id::freeze_entity_position, m_entity, true);
    invoker.call_void(native_id::set_entity_coords_no_offset, m_entity, m_target, false, false, false, 0.0f);
}

void teleport::tick_settling()
{
    natives& invoker = natives::get();

    invoker.call_void(native_id::request_collision_at_coord, m_target);

    bool loaded = invoker.call<bool>(native_id::has_collision_loaded_around_entity, m_entity);

    if (!loaded && ++m_waited < SETTLE_WAIT_FRAMES)
        return;

    console::get().log(log_level::ok, "arrived at %.1f %.1f %.1f%s", m_target.x, m_target.y, m_target.z, loaded ? "" : " without collision");

    invoker.call_void(native_id::freeze_entity_position, m_entity, false);

    if (m_in_vehicle)
        invoker.call<bool>(native_id::set_vehicle_on_ground_properly, m_entity, true, 0, false);

    m_active = false;
}

void teleport::tick()
{
    if (!m_active)
        return;

    if (m_loading)
        tick_loading();
    else
        tick_settling();
}

void teleport::to_waypoint()
{
    natives& invoker = natives::get();

    if (!invoker.call<bool>(native_id::is_waypoint_active))
    {
        console::get().log(log_level::warn, "no waypoint is set on the map");
        return;
    }

    vector3 waypoint = invoker.call<vector3>(native_id::get_waypoint_coords);
    waypoint.z = 0.0f;

    to_position(waypoint, true);
}

void teleport::forward()
{
    natives& invoker = natives::get();

    entity_ref entity = subject();
    if (!entity.valid())
        return;

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, entity, true);
    vector3 direction = invoker.call<vector3>(native_id::get_entity_forward_vector, entity);

    position.x += direction.x * FORWARD_DISTANCE;
    position.y += direction.y * FORWARD_DISTANCE;
    position.z += direction.z * FORWARD_DISTANCE;

    to_position(position, false);
}

void teleport::to_typed(const char* text)
{
    char buffer[64] = {};
    snprintf(buffer, sizeof(buffer), "%s", text ? text : "");

    for (char* cursor = buffer; *cursor; ++cursor)
    {
        if (*cursor == ',' || *cursor == '_')
            *cursor = ' ';
    }

    vector3 position {};
    int parsed = sscanf_s(buffer, "%f %f %f", &position.x, &position.y, &position.z);

    if (parsed < 2)
    {
        console::get().log(log_level::warn, "type the coordinates as x, y and optionally z");
        return;
    }

    to_position(position, parsed < 3);
}

void teleport::save_slot()
{
    natives& invoker = natives::get();

    if (m_slot < 0 || m_slot >= max_slots)
        return;

    entity_ref entity = subject();
    if (!entity.valid())
        return;

    m_slots[m_slot] = invoker.call<vector3>(native_id::get_entity_coords, entity, true);
    m_slot_headings[m_slot] = invoker.call<float>(native_id::get_entity_heading, entity);
    m_slot_used[m_slot] = true;

    console::get().log(log_level::ok, "slot %d saved at %.1f %.1f %.1f", m_slot + 1, m_slots[m_slot].x, m_slots[m_slot].y, m_slots[m_slot].z);
}

void teleport::load_slot()
{
    natives& invoker = natives::get();

    if (m_slot < 0 || m_slot >= max_slots || !m_slot_used[m_slot])
    {
        console::get().log(log_level::warn, "slot %d holds no position yet", m_slot + 1);
        return;
    }

    to_position(m_slots[m_slot], false);

    if (m_active)
        invoker.call_void(native_id::set_entity_heading, m_entity, m_slot_headings[m_slot]);
}

const char* teleport::describe_slot(int32_t index)
{
    static char text[48];

    teleport& self = teleport::get();

    if (index < 0 || index >= max_slots)
        return "?";

    if (!self.m_slot_used[index])
        snprintf(text, sizeof(text), "%d: empty", index + 1);
    else
        snprintf(text, sizeof(text), "%d: %.0f %.0f %.0f", index + 1, self.m_slots[index].x, self.m_slots[index].y, self.m_slots[index].z);

    return text;
}