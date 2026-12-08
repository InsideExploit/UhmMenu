#include "vehicle.hpp"
#include "features/player/player.hpp"
#include "utils/console/console.hpp"

#define FULL_HEALTH 1000.0f
#define BOOST_SPEED 35.0f
#define NEAREST_RADIUS 40.0f
#define DOOR_COUNT 6
#define TYRE_COUNT 8
#define TOP_SPEED_STEP 10
#define MAX_SPEED_STEP 20.0f

vehicle& vehicle::get()
{
    static vehicle instance;
    return instance;
}

bool vehicle::init()
{
    return true;
}

void vehicle::shutdown()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable)
        return;

    if (m_applied_to.valid() && invoker.call<bool>(native_id::does_entity_exist, m_applied_to))
        restore(m_applied_to);
}

entity_ref vehicle::current()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return entity_ref {};

    if (invoker.call<bool>(native_id::is_ped_in_any_vehicle, ped, false, false, false))
    {
        entity_ref used = invoker.call<entity_ref>(native_id::get_vehicle_ped_is_using, ped, false);
        if (used.valid())
            return used;
    }

    entity_ref last = invoker.call<entity_ref>(native_id::get_players_last_vehicle);
    if (last.valid() && invoker.call<bool>(native_id::does_entity_exist, last))
        return last;

    return entity_ref {};
}

void vehicle::apply_god_mode(entity_ref target, bool enabled)
{
    natives& invoker = natives::get();

    invoker.call_void(native_id::set_entity_invincible, target, enabled);
    invoker.call_void(native_id::set_vehicle_strong, target, enabled);
    invoker.call_void(native_id::set_vehicle_has_strong_axles, target, enabled);
    invoker.call_void(native_id::set_vehicle_has_unbreakable_lights, target, enabled);
    invoker.call_void(native_id::set_vehicle_can_be_visibly_damaged, target, !enabled);
    invoker.call_void(native_id::set_vehicle_can_break, target, !enabled);
    invoker.call_void(native_id::set_vehicle_wheels_can_break, target, !enabled);
    invoker.call_void(native_id::set_vehicle_engine_can_degrade, target, !enabled);
    invoker.call_void(native_id::set_vehicle_tyres_can_burst, target, !enabled);
}

void vehicle::restore(entity_ref target)
{
    natives& invoker = natives::get();

    if (m_god_mode_applied)
        apply_god_mode(target, false);

    if (m_no_gravity_applied)
        invoker.call_void(native_id::set_vehicle_gravity, target, true);

    if (m_fullbeam_applied)
        invoker.call_void(native_id::set_vehicle_fullbeam, target, false);

    if (m_lights_applied)
        invoker.call_void(native_id::set_vehicle_lights, target, 0);

    if (m_interior_light_applied)
        invoker.call_void(native_id::set_vehicle_interior_light, target, false);

    if (m_indicators_applied)
    {
        invoker.call_void(native_id::set_vehicle_indicator_lights, target, false, false);
        invoker.call_void(native_id::set_vehicle_indicator_lights, target, true, false);
    }

    if (m_alarm_applied)
        invoker.call_void(native_id::set_vehicle_alarm, target, false);

    if (m_handbrake_applied)
        invoker.call_void(native_id::set_vehicle_handbrake, target, false);

    if (m_burnout_applied)
        invoker.call_void(native_id::set_vehicle_burnout, target, false);

    if (m_top_speed_applied != 0)
        invoker.call_void(native_id::modify_vehicle_top_speed, target, 0.0f);

    if (m_max_speed_applied != 0)
        invoker.call_void(native_id::set_vehicle_max_speed, target, 0.0f);

    m_god_mode_applied = false;
    m_no_gravity_applied = false;
    m_lights_applied = false;
    m_fullbeam_applied = false;
    m_interior_light_applied = false;
    m_indicators_applied = false;
    m_alarm_applied = false;
    m_handbrake_applied = false;
    m_burnout_applied = false;
    m_stolen_applied = false;
    m_top_speed_applied = 0;
    m_max_speed_applied = 0;
    m_dirt_applied = 0;
    m_applied_to = entity_ref {};
}

void vehicle::tick()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    // toggles only act on the vehicle the player sits in; the previous one is restored when they leave it
    entity_ref target {};
    if (invoker.call<bool>(native_id::is_ped_in_any_vehicle, ped, false, false, false))
        target = invoker.call<entity_ref>(native_id::get_vehicle_ped_is_using, ped, false);

    bool same = target.m_low == m_applied_to.m_low && target.m_high == m_applied_to.m_high;

    if (!same && m_applied_to.valid())
    {
        if (invoker.call<bool>(native_id::does_entity_exist, m_applied_to))
            restore(m_applied_to);
        else
            restore(entity_ref {});
    }

    if (!target.valid())
        return;

    m_applied_to = target;

    if (m_god_mode != m_god_mode_applied)
    {
        apply_god_mode(target, m_god_mode);
        m_god_mode_applied = m_god_mode;
    }

    if (m_god_mode || m_auto_repair)
    {
        float engine = invoker.call<float>(native_id::get_vehicle_engine_health, target);
        float body = invoker.call<float>(native_id::get_vehicle_body_health, target);

        if (engine < FULL_HEALTH || body < FULL_HEALTH)
            repair();
    }

    if (m_engine_always_on)
        invoker.call_void(native_id::set_vehicle_engine_on, target, true, true, false);

    if (m_no_gravity != m_no_gravity_applied)
    {
        invoker.call_void(native_id::set_vehicle_gravity, target, !m_no_gravity);
        m_no_gravity_applied = m_no_gravity;
    }

    if (m_lights_on != m_lights_applied)
    {
        // 0 lets the game decide, 2 forces them on
        invoker.call_void(native_id::set_vehicle_lights, target, m_lights_on ? 2 : 0);
        m_lights_applied = m_lights_on;
    }

    if (m_fullbeam != m_fullbeam_applied)
    {
        invoker.call_void(native_id::set_vehicle_fullbeam, target, m_fullbeam);
        m_fullbeam_applied = m_fullbeam;
    }

    if (m_interior_light != m_interior_light_applied)
    {
        invoker.call_void(native_id::set_vehicle_interior_light, target, m_interior_light);
        m_interior_light_applied = m_interior_light;
    }

    if (m_indicators != m_indicators_applied)
    {
        invoker.call_void(native_id::set_vehicle_indicator_lights, target, false, m_indicators);
        invoker.call_void(native_id::set_vehicle_indicator_lights, target, true, m_indicators);
        m_indicators_applied = m_indicators;
    }

    if (m_alarm != m_alarm_applied)
    {
        invoker.call_void(native_id::set_vehicle_alarm, target, m_alarm);
        m_alarm_applied = m_alarm;
    }

    if (m_handbrake != m_handbrake_applied)
    {
        invoker.call_void(native_id::set_vehicle_handbrake, target, m_handbrake);
        m_handbrake_applied = m_handbrake;
    }

    if (m_burnout != m_burnout_applied)
    {
        invoker.call_void(native_id::set_vehicle_burnout, target, m_burnout);
        m_burnout_applied = m_burnout;
    }

    if (m_stolen != m_stolen_applied)
    {
        invoker.call_void(native_id::set_vehicle_is_stolen, target, m_stolen);
        m_stolen_applied = m_stolen;
    }

    // the power cheat only lasts a frame, so it is re-applied every tick while above 1
    if (m_power > 1)
        invoker.call_void(native_id::set_vehicle_cheat_power_increase, target, static_cast<float>(m_power));

    if (m_top_speed != m_top_speed_applied)
    {
        invoker.call_void(native_id::modify_vehicle_top_speed, target, static_cast<float>(m_top_speed * TOP_SPEED_STEP));
        m_top_speed_applied = m_top_speed;
    }

    if (m_max_speed != m_max_speed_applied)
    {
        invoker.call_void(native_id::set_vehicle_max_speed, target, m_max_speed > 0 ? static_cast<float>(m_max_speed) * MAX_SPEED_STEP / 3.6f : 0.0f);
        m_max_speed_applied = m_max_speed;
    }

    if (m_dirt != m_dirt_applied)
    {
        invoker.call_void(native_id::set_vehicle_dirt_level, target, static_cast<float>(m_dirt) * 1.5f);
        m_dirt_applied = m_dirt;
    }
}

void vehicle::repair()
{
    natives& invoker = natives::get();

    entity_ref target = current();
    if (!target.valid())
        return;

    invoker.call_void(native_id::set_vehicle_fixed, target);
    invoker.call_void(native_id::set_vehicle_engine_health, target, FULL_HEALTH);
    invoker.call_void(native_id::set_vehicle_body_health, target, FULL_HEALTH);
    invoker.call_void(native_id::set_vehicle_petrol_tank_health, target, FULL_HEALTH);

    for (int32_t tyre = 0; tyre < TYRE_COUNT; ++tyre)
        invoker.call_void(native_id::set_vehicle_tyre_fixed, target, tyre);
}

void vehicle::clean()
{
    natives& invoker = natives::get();

    entity_ref target = current();
    if (!target.valid())
        return;

    invoker.call_void(native_id::set_vehicle_dirt_level, target, 0.0f);
    invoker.call_void(native_id::set_vehicle_wet_level, target, 0.0f);
    invoker.call_void(native_id::set_vehicle_mud_level, target, 0.0f);
    m_dirt = 0;
    m_dirt_applied = 0;
}

void vehicle::flip_upright()
{
    entity_ref target = current();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::set_vehicle_on_ground_properly, target, true, 0, false);
}

void vehicle::boost()
{
    natives& invoker = natives::get();

    entity_ref target = current();
    if (!target.valid())
        return;

    float speed = invoker.call<float>(native_id::get_entity_speed, target);
    invoker.call_void(native_id::set_vehicle_forward_speed, target, speed + BOOST_SPEED, false);
}

void vehicle::stop()
{
    entity_ref target = current();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::set_vehicle_forward_speed, target, 0.0f, false);
}

void vehicle::explode()
{
    entity_ref target = current();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::explode_vehicle, target, true, false, entity_ref {});
}

void vehicle::remove()
{
    natives& invoker = natives::get();

    entity_ref target = current();
    if (!target.valid())
        return;

    if (m_applied_to.valid())
        restore(m_applied_to);

    entity_ref handle = target;
    invoker.call_void(native_id::set_entity_as_mission_entity, handle, true, true);
    invoker.call_void(native_id::delete_vehicle, &handle);
}

void vehicle::enter_nearest()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, ped, true);

    // flags 70 as in gta v: any model, ignore the one the player sits in, driveable only
    entity_ref nearest = invoker.call<entity_ref>(native_id::get_closest_vehicle, position, NEAREST_RADIUS, 0u, 70);

    if (!nearest.valid() || !invoker.call<bool>(native_id::does_entity_exist, nearest))
    {
        console::get().log(log_level::warn, "no vehicle within %.0f m", NEAREST_RADIUS);
        return;
    }

    invoker.call_void(native_id::set_ped_into_vehicle, ped, nearest, -1);
}

void vehicle::open_doors()
{
    natives& invoker = natives::get();

    entity_ref target = current();
    if (!target.valid())
        return;

    for (int32_t door = 0; door < DOOR_COUNT; ++door)
        invoker.call_void(native_id::set_vehicle_door_open, target, door, false, false);
}

void vehicle::close_doors()
{
    entity_ref target = current();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::set_vehicle_doors_shut, target, false);
}

void vehicle::lock_doors()
{
    entity_ref target = current();
    if (!target.valid())
        return;

    // 2 is locked, 1 unlocked, as in gta v
    natives::get().call_void(native_id::set_vehicle_doors_locked, target, 2);
}

void vehicle::unlock_doors()
{
    entity_ref target = current();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::set_vehicle_doors_locked, target, 1);
}

void vehicle::windows_down()
{
    entity_ref target = current();
    if (!target.valid())
        return;

    natives::get().call_void(native_id::roll_down_windows, target);
}

void vehicle::burst_tyres()
{
    natives& invoker = natives::get();

    entity_ref target = current();
    if (!target.valid())
        return;

    invoker.call_void(native_id::set_vehicle_tyres_can_burst, target, true);

    for (int32_t tyre = 0; tyre < TYRE_COUNT; ++tyre)
        invoker.call_void(native_id::set_vehicle_tyre_burst, target, tyre, true, 1000.0f);
}

void vehicle::fix_tyres()
{
    natives& invoker = natives::get();

    entity_ref target = current();
    if (!target.valid())
        return;

    for (int32_t tyre = 0; tyre < TYRE_COUNT; ++tyre)
        invoker.call_void(native_id::set_vehicle_tyre_fixed, target, tyre);
}