#pragma once

#include <cstdint>

// weather type names from the 1.0.2.1 weather data, the game resolves them through its alias table
struct weather_entry
{
    const char* m_label;
    const char* m_name;
};

static const weather_entry g_weather_types[] =
{
    { "High pressure", "HIGHPRESSURE" },
    { "Sunny", "SUNNY" },
    { "Clear", "CLEAR" },
    { "Misty", "MISTY" },
    { "Patchy mist", "PATCHYMIST" },
    { "Fog", "FOG" },
    { "Very foggy", "VERYFOGGY" },
    { "Sea fog", "SEAFOG" },
    { "Scattered clouds", "SCATTEREDCLOUDS" },
    { "Clouds", "CLOUDS" },
    { "Mixed", "MIXED" },
    { "Mixed heavy", "MIXEDHEAVY" },
    { "Overcast bright", "OVERCASTBRIGHT" },
    { "Overcast", "OVERCAST" },
    { "Overcast dark", "OVERCASTDARK" },
    { "Hazy", "HAZEY" },
    { "Very hazy", "VERYHAZEY" },
    { "Drizzle", "DRIZZLE" },
    { "Shower", "SHOWER" },
    { "Rain", "RAIN" },
    { "Heavy rain", "HEAVYRAIN" },
    { "Thunder", "THUNDER" },
    { "Thunder and lightning", "THUNDERLIGHTNING" },
    { "Thunderstorm", "THUNDERSTORM" },
    { "Tropical storm", "TROPICALSTORM" },
    { "Hurricane", "HURRICANE" },
    { "Hail", "HAIL" },
    { "Sandstorm", "SANDSTORM" },
    { "Convection", "CONVECTION" },
};

static const int32_t g_weather_count = 29;