#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

class teleport
{
public:
    static teleport& get();

    bool init();
    void shutdown();

    // finishes a pending teleport once the world has loaded around the target
    void tick();

    void to_waypoint();
    void forward();
    void to_position(vector3 position, bool find_ground);
    void to_typed(const char* text);
    void save_slot();
    void load_slot();

    static const char* describe_slot(int32_t index);

    inline bool busy() const
    {
        return m_active;
    }

    static constexpr int32_t max_slots = 5;

    int32_t m_slot = 0;

private:
    teleport() = default;

    teleport(const teleport&) = delete;
    teleport& operator=(const teleport&) = delete;

    // the vehicle the player sits in, otherwise the player ped
    entity_ref subject();

    // a far teleport streams the target in first, then the entity moves and settles on loaded collision
    void begin_loading();
    void place();
    void tick_loading();
    void tick_settling();

    bool m_active = false;
    bool m_loading = false;
    bool m_find_ground = false;
    bool m_in_vehicle = false;
    int32_t m_waited = 0;
    entity_ref m_entity;
    vector3 m_target;
    vector3 m_slots[max_slots];
    float m_slot_headings[max_slots] = {};
    bool m_slot_used[max_slots] = {};
};