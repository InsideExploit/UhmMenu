#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

// spawns vehicles and peds through the game's async creators, replaying the
// argument blocks the creation module learned from the game's own calls
class spawner
{
public:
    static spawner& get();

    bool init();
    void shutdown();

    void tick();

    void spawn_last_vehicle();
    void spawn_nearby_vehicle();
    void clone_player();
    void spawn_bodyguard();
    void delete_spawned();
    void apply_outfit();

    static const char* describe_nearby(int32_t index);
    static const char* describe_outfit(int32_t index);

    static constexpr int32_t max_nearby = 8;
    static constexpr int32_t max_spawned = 16;

    int32_t m_nearby_index = 0;
    int32_t m_outfit_index = 0;
    bool m_bodyguard_invincible = true;

private:
    spawner() = default;

    spawner(const spawner&) = delete;
    spawner& operator=(const spawner&) = delete;

    enum class spawn_kind
    {
        vehicle,
        clone,
        bodyguard,
    };

    struct pending_spawn
    {
        bool m_active = false;
        spawn_kind m_kind = spawn_kind::vehicle;
        uint64_t m_model = 0;
        vector3 m_position {};
        float m_heading = 0.0f;
        int32_t m_waited = 0;
    };

    // after a ped is requested the world is watched for it to appear, since the task handle cannot be read
    struct ped_watch
    {
        bool m_active = false;
        spawn_kind m_kind = spawn_kind::clone;
        uint64_t m_model = 0;
        vector3 m_position {};
        int32_t m_frames = 0;
    };

    void queue(spawn_kind kind, uint64_t model, float distance);
    void fire(const pending_spawn& spawn);
    void watch_tick();
    void refresh_nearby();
    void setup_bodyguard(entity_ref ped);
    bool known(entity_ref ped) const;
    int32_t nearby(native_id id, entity_ref target, entity_ref* out, int32_t capacity);

    pending_spawn m_pending;
    ped_watch m_watch;

    entity_ref m_spawned[max_spawned];
    int32_t m_spawned_count = 0;

    entity_ref m_group {};
    bool m_group_ready = false;

    uint64_t m_nearby_models[max_nearby] = {};
    int32_t m_nearby_count = 0;
    uint32_t m_frame = 0;
};