#include <cstdio>

#include "world.hpp"
#include "weather_list.hpp"
#include "features/player/player.hpp"
#include "utils/console/console.hpp"
#include "utils/game/game.hpp"
#include "utils/hash/hash.hpp"
#include "utils/natives/natives.hpp"

// 1.0.2.1 offset of the snow level the weather system hands to the renderer
#define SNOW_LEVEL_RVA 0x0AB46208
#define CLEAR_AREA_RADIUS 200.0f

world& world::get()
{
    static world instance;
    return instance;
}

bool world::init()
{
    return true;
}

void world::shutdown()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable)
        return;

    if (m_freeze_time_applied)
        invoker.call_void(native_id::pause_clock, false, 0);

    if (m_time_scale_applied != 10)
        invoker.call_void(native_id::set_time_scale, 1.0f);

    if (m_freeze_weather_applied)
        invoker.call_void(native_id::set_weather_type_frozen, false);

    if (m_snow_applied)
    {
        float* snow = reinterpret_cast<float*>(game::get().rva_to_address(SNOW_LEVEL_RVA));
        if (snow)
            *snow = 0.0f;
    }

    if (m_gravity_applied != 0)
        invoker.call_void(native_id::set_gravity_level, 0);

    if (!m_random_boats_applied)
        invoker.call_void(native_id::set_random_boats, true);

    if (!m_random_trains_applied)
        invoker.call_void(native_id::set_random_trains, true);

    if (!m_random_cops_applied)
        invoker.call_void(native_id::set_create_random_cops, true);
}

void world::tick()
{
    tick_time();
    tick_weather();
    tick_population();
}

void world::tick_time()
{
    natives& invoker = natives::get();

    if (m_freeze_time != m_freeze_time_applied)
    {
        invoker.call_void(native_id::pause_clock, m_freeze_time, 0);
        m_freeze_time_applied = m_freeze_time;
    }

    if (m_time_scale != m_time_scale_applied)
    {
        invoker.call_void(native_id::set_time_scale, static_cast<float>(m_time_scale) / 10.0f);
        m_time_scale_applied = m_time_scale;
    }

    // the hour and minute follow the clock until the user moves one of them, then the clock follows
    if (m_hour != m_hour_applied || m_minute != m_minute_applied)
    {
        if (m_hour_applied >= 0)
            invoker.call_void(native_id::set_clock_time, m_hour, m_minute, 0, false);

        m_hour_applied = m_hour;
        m_minute_applied = m_minute;
        return;
    }

    m_hour = invoker.call<int32_t>(native_id::get_clock_hours);
    m_minute = invoker.call<int32_t>(native_id::get_clock_minutes);
    m_hour_applied = m_hour;
    m_minute_applied = m_minute;
}

void world::tick_weather()
{
    natives& invoker = natives::get();

    if (m_freeze_weather != m_freeze_weather_applied)
    {
        invoker.call_void(native_id::set_weather_type_frozen, m_freeze_weather);
        m_freeze_weather_applied = m_freeze_weather;
    }

    if (m_rain != m_rain_applied)
    {
        invoker.call_void(native_id::set_rain, static_cast<float>(m_rain) / 10.0f);
        m_rain_applied = m_rain;
    }

    if (m_wind != m_wind_applied)
    {
        invoker.call_void(native_id::set_wind_speed, static_cast<float>(m_wind));
        m_wind_applied = m_wind;
    }

    if (m_gravity != m_gravity_applied)
    {
        invoker.call_void(native_id::set_gravity_level, m_gravity);
        m_gravity_applied = m_gravity;
    }

    // the weather system only writes the snow level when the weather changes, so the override is rewritten every tick
    if (m_snow || m_snow_applied)
    {
        float* snow = reinterpret_cast<float*>(game::get().rva_to_address(SNOW_LEVEL_RVA));
        if (snow)
            *snow = m_snow ? 1.0f : 0.0f;

        m_snow_applied = m_snow;
    }
}

void world::tick_population()
{
    natives& invoker = natives::get();

    if (m_ped_density != 10)
        invoker.call_void(native_id::set_ped_density_multiplier_this_frame, static_cast<float>(m_ped_density) / 10.0f);

    if (m_vehicle_density != 10)
    {
        float multiplier = static_cast<float>(m_vehicle_density) / 10.0f;
        invoker.call_void(native_id::set_vehicle_density_multiplier_this_frame, multiplier);
        invoker.call_void(native_id::set_random_vehicle_density_multiplier_this_frame, multiplier);
    }

    if (m_parked_density != 10)
        invoker.call_void(native_id::set_parked_vehicle_density_multiplier_this_frame, static_cast<float>(m_parked_density) / 10.0f);

    if (m_random_boats != m_random_boats_applied)
    {
        invoker.call_void(native_id::set_random_boats, m_random_boats);
        m_random_boats_applied = m_random_boats;
    }

    if (m_random_trains != m_random_trains_applied)
    {
        invoker.call_void(native_id::set_random_trains, m_random_trains);
        m_random_trains_applied = m_random_trains;
    }

    if (m_random_cops != m_random_cops_applied)
    {
        invoker.call_void(native_id::set_create_random_cops, m_random_cops);
        m_random_cops_applied = m_random_cops;
    }
}

void world::set_weather(int32_t index)
{
    if (index < 0 || index >= g_weather_count)
        return;

    const weather_entry& entry = g_weather_types[index];
    console::get().field("weather", "%s = 0x%08X", entry.m_name, joaat(entry.m_name));

    // the two flags ask for the change right now and keep it until something else sets the weather
    natives::get().call_void(native_id::set_weather_type, joaat(entry.m_name), true, true, false, 0.0f, false, false);
}

void world::random_weather()
{
    natives& invoker = natives::get();

    m_freeze_weather = false;

    invoker.call_void(native_id::set_weather_type_frozen, false);
    invoker.call_void(native_id::clear_override_weather);
    invoker.call_void(native_id::clear_weather_type_persist);
    m_freeze_weather_applied = false;
}

void world::clear_area()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, ped, true);
    invoker.call_void(native_id::clear_area, position, CLEAR_AREA_RADIUS, 0);
}

const char* world::describe_tenths(int32_t value)
{
    static char text[16];

    snprintf(text, sizeof(text), "x%d.%d", value / 10, value % 10);
    return text;
}