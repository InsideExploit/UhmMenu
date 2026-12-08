#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

// spawns vehicles through the game's async creator, replaying the argument
// block the creation module learned from the game's own calls
class spawner
{
public:
    static spawner& get();

    bool init();
    void shutdown();

    void tick();

    void spawn_last_vehicle();

    // spawns a vehicle by its 64 bit model key or by its model name, after the game confirms the model
    void spawn_model(uint64_t model);
    void spawn_named(const char* name);
    void apply_outfit();

    // true from the moment a vehicle is requested until it appeared or the wait ran out
    bool busy() const
    {
        return m_pending.m_active || m_watch.m_active;
    }

    static const char* describe_outfit(int32_t index);

    static constexpr int32_t max_known = 24;

    int32_t m_outfit_index = 0;

private:
    spawner() = default;

    spawner(const spawner&) = delete;
    spawner& operator=(const spawner&) = delete;

    struct pending_spawn
    {
        bool m_active = false;
        uint64_t m_model = 0;
        vector3 m_position {};
        float m_heading = 0.0f;
        int32_t m_waited = 0;
    };

    struct spawn_watch
    {
        bool m_active = false;
        uint64_t m_model = 0;
        entity_ref m_known[max_known] = {};
        int32_t m_known_count = 0;
        int32_t m_waited = 0;
    };

    void queue(uint64_t model);
    void fire(const pending_spawn& spawn);
    void describe_gate(uint64_t model);
    void watch_spawn();
    int32_t nearby(native_id id, entity_ref target, entity_ref* out, int32_t capacity);

    pending_spawn m_pending;
    spawn_watch m_watch;

};