#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

class vehicle
{
public:
    static vehicle& get();

    bool init();
    void shutdown();

    // applies the toggles to the vehicle the player sits in, every script tick
    void tick();

    // the vehicle the player is using, else the last one driven
    entity_ref current();

    void repair();
    void clean();
    void flip_upright();
    void boost();
    void stop();
    void explode();
    void remove();
    void enter_nearest();
    void open_doors();
    void close_doors();
    void lock_doors();
    void unlock_doors();
    void windows_down();
    void burst_tyres();
    void fix_tyres();

    bool m_god_mode = false;
    bool m_auto_repair = false;
    bool m_engine_always_on = false;
    bool m_no_gravity = false;
    bool m_lights_on = false;
    bool m_fullbeam = false;
    bool m_interior_light = false;
    bool m_indicators = false;
    bool m_alarm = false;
    bool m_handbrake = false;
    bool m_burnout = false;
    bool m_stolen = false;
    int32_t m_power = 1;
    int32_t m_top_speed = 0;
    int32_t m_max_speed = 0;
    int32_t m_dirt = 0;

private:
    vehicle() = default;

    vehicle(const vehicle&) = delete;
    vehicle& operator=(const vehicle&) = delete;

    void apply_god_mode(entity_ref target, bool enabled);
    void restore(entity_ref target);

    entity_ref m_applied_to {};
    bool m_god_mode_applied = false;
    bool m_no_gravity_applied = false;
    bool m_lights_applied = false;
    bool m_fullbeam_applied = false;
    bool m_interior_light_applied = false;
    bool m_indicators_applied = false;
    bool m_alarm_applied = false;
    bool m_handbrake_applied = false;
    bool m_burnout_applied = false;
    bool m_stolen_applied = false;
    int32_t m_top_speed_applied = 0;
    int32_t m_max_speed_applied = 0;
    int32_t m_dirt_applied = 0;
};