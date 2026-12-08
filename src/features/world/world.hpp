#pragma once

#include <cstdint>

class world
{
public:
    static world& get();

    bool init();
    void shutdown();

    // applies the time, weather and population settings every script tick
    void tick();

    void set_weather(int32_t index);
    void random_weather();
    void clear_area();

    static const char* describe_tenths(int32_t value);

    bool m_freeze_time = false;
    int32_t m_hour = 12;
    int32_t m_minute = 0;
    int32_t m_time_scale = 10;
    bool m_freeze_weather = false;
    bool m_snow = false;
    int32_t m_rain = 0;
    int32_t m_wind = 0;
    int32_t m_gravity = 0;
    int32_t m_ped_density = 10;
    int32_t m_vehicle_density = 10;
    int32_t m_parked_density = 10;
    bool m_random_boats = true;
    bool m_random_trains = true;
    bool m_random_cops = true;

private:
    world() = default;

    world(const world&) = delete;
    world& operator=(const world&) = delete;

    void tick_time();
    void tick_weather();
    void tick_population();

    bool m_freeze_time_applied = false;
    int32_t m_hour_applied = -1;
    int32_t m_minute_applied = -1;
    int32_t m_time_scale_applied = 10;
    bool m_freeze_weather_applied = false;
    bool m_snow_applied = false;
    int32_t m_rain_applied = 0;
    int32_t m_wind_applied = 0;
    int32_t m_gravity_applied = 0;
    bool m_random_boats_applied = true;
    bool m_random_trains_applied = true;
    bool m_random_cops_applied = true;
};