#include <cstdio>
#include <cstring>

#include "spawner.hpp"
#include "features/player/player.hpp"
#include "features/vehicle/vehicle.hpp"
#include "utils/console/console.hpp"
#include "utils/creation/creation.hpp"
#include "utils/hash/hash.hpp"

#define NEARBY_REFRESH_FRAMES 30
#define NEARBY_CAPACITY 24
#define MODEL_WAIT_FRAMES 240
#define WATCH_FRAMES 900
#define WATCH_RADIUS 6.0f
#define VEHICLE_DISTANCE 7.0f
#define PED_DISTANCE 2.5f
#define BODYGUARD_LOADOUT "LO_MISSION_DEFAULT_CARBINE"

spawner& spawner::get()
{
    static spawner instance;
    return instance;
}

bool spawner::init()
{
    return true;
}

void spawner::shutdown()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable)
        return;

    if (m_group_ready)
    {
        invoker.call_void(native_id::remove_group, m_group);
        m_group_ready = false;
    }
}

static uint64_t pack_floats(float low, float high)
{
    uint32_t low_bits = 0;
    uint32_t high_bits = 0;
    memcpy(&low_bits, &low, sizeof(low_bits));
    memcpy(&high_bits, &high, sizeof(high_bits));
    return static_cast<uint64_t>(low_bits) | (static_cast<uint64_t>(high_bits) << 32);
}

static uint64_t replace_low(uint64_t cell, float value)
{
    uint32_t bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return (cell & 0xFFFFFFFF00000000ull) | bits;
}

// calls a native handler straight with a replayed argument block
static void invoke_raw(native_id id, uint64_t* args, int32_t argc)
{
    native_handler handler = natives::get().find(id);
    if (!handler)
        return;

    uint64_t result[2] = {};
    native_context context {};
    context.m_args = args;
    context.m_result = result;
    context.m_arg_count = argc;
    context.m_result_count = 1;
    handler(&context);
}

int32_t spawner::nearby(native_id id, entity_ref target, entity_ref* out, int32_t capacity)
{
    natives& invoker = natives::get();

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

void spawner::tick()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    creation::get().m_player = ped;

    m_frame++;

    if (m_frame % NEARBY_REFRESH_FRAMES == 0)
        refresh_nearby();

    if (m_pending.m_active)
    {
        invoker.call_void(native_id::request_model, m_pending.m_model, false);

        bool loaded = invoker.call<bool>(native_id::has_model_loaded, m_pending.m_model);

        if (loaded || ++m_pending.m_waited > MODEL_WAIT_FRAMES)
        {
            fire(m_pending);
            m_pending.m_active = false;
        }
    }

    if (m_watch.m_active)
        watch_tick();
}

void spawner::refresh_nearby()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    entity_ref found[NEARBY_CAPACITY];
    int32_t count = nearby(native_id::get_ped_nearby_vehicles, ped, found, NEARBY_CAPACITY);

    m_nearby_count = 0;

    for (int32_t index = 0; index < count && m_nearby_count < max_nearby; ++index)
    {
        uint64_t model = invoker.call<uint64_t>(native_id::get_entity_model, found[index]);
        if (model == 0)
            continue;

        bool duplicate = false;
        for (int32_t known_index = 0; known_index < m_nearby_count; ++known_index)
            duplicate |= m_nearby_models[known_index] == model;

        if (!duplicate)
            m_nearby_models[m_nearby_count++] = model;
    }
}

void spawner::queue(spawn_kind kind, uint64_t model, float distance)
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid() || model == 0)
        return;

    creation_kind needed = kind == spawn_kind::vehicle ? creation_kind::vehicle : creation_kind::ped;
    bool have_ped = creation::get().learned(creation_kind::ped) || creation::get().learned(creation_kind::ped_from_model);

    if ((kind == spawn_kind::vehicle && !creation::get().learned(needed)) || (kind != spawn_kind::vehicle && !have_ped))
    {
        console::get().log(log_level::warn, "the game has not spawned a %s through its scripts yet, play a mission or world event first", kind == spawn_kind::vehicle ? "vehicle" : "ped");
        return;
    }

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, ped, true);
    vector3 forward = invoker.call<vector3>(native_id::get_entity_forward_vector, ped);

    m_pending.m_active = true;
    m_pending.m_kind = kind;
    m_pending.m_model = model;
    m_pending.m_position = { position.x + forward.x * distance, position.y + forward.y * distance, position.z + 0.5f, 0.0f };
    m_pending.m_heading = invoker.call<float>(native_id::get_entity_heading, ped);
    m_pending.m_waited = 0;
}

void spawner::fire(const pending_spawn& spawn)
{
    creation& learner = creation::get();

    if (spawn.m_kind == spawn_kind::vehicle)
    {
        captured_call replay = learner.call(creation_kind::vehicle);
        if (replay.m_argc < 14)
            return;

        // block layout: model +0x00, position +0x20, heading +0x30; cells 12 and 13 stay the game's cancellation and type tokens
        replay.m_args[0] = spawn.m_model;
        replay.m_args[4] = pack_floats(spawn.m_position.x, spawn.m_position.y);
        replay.m_args[5] = replace_low(replay.m_args[5], spawn.m_position.z);
        replay.m_args[6] = replace_low(replay.m_args[6], spawn.m_heading);

        invoke_raw(native_id::vi_create_vehicle_async, replay.m_args, replay.m_argc);
        return;
    }

    bool use_v1 = learner.learned(creation_kind::ped);
    captured_call replay = learner.call(use_v1 ? creation_kind::ped : creation_kind::ped_from_model);
    if (replay.m_argc < 13)
        return;

    // both ped creators start with model, position (two cells) and heading
    replay.m_args[0] = spawn.m_model;
    replay.m_args[1] = pack_floats(spawn.m_position.x, spawn.m_position.y);
    replay.m_args[2] = replace_low(replay.m_args[2], spawn.m_position.z);
    replay.m_args[3] = replace_low(replay.m_args[3], spawn.m_heading);

    invoke_raw(use_v1 ? native_id::vi_create_ped_async : native_id::vi_create_ped_from_model_async, replay.m_args, replay.m_argc);

    m_watch.m_active = true;
    m_watch.m_kind = spawn.m_kind;
    m_watch.m_model = spawn.m_model;
    m_watch.m_position = spawn.m_position;
    m_watch.m_frames = 0;
}

bool spawner::known(entity_ref ped) const
{
    for (int32_t index = 0; index < m_spawned_count; ++index)
    {
        if (m_spawned[index].m_low == ped.m_low && m_spawned[index].m_high == ped.m_high)
            return true;
    }

    return false;
}

void spawner::watch_tick()
{
    natives& invoker = natives::get();

    if (++m_watch.m_frames > WATCH_FRAMES)
    {
        m_watch.m_active = false;
        return;
    }

    entity_ref player_ped = player::get().ped();
    entity_ref found[NEARBY_CAPACITY];
    int32_t count = nearby(native_id::get_ped_nearby_peds, player_ped, found, NEARBY_CAPACITY);

    for (int32_t index = 0; index < count; ++index)
    {
        entity_ref candidate = found[index];

        if (known(candidate) || invoker.call<bool>(native_id::is_ped_a_player, candidate))
            continue;

        if (invoker.call<uint64_t>(native_id::get_entity_model, candidate) != m_watch.m_model)
            continue;

        vector3 position = invoker.call<vector3>(native_id::get_entity_coords, candidate, true);
        float dx = position.x - m_watch.m_position.x;
        float dy = position.y - m_watch.m_position.y;
        float dz = position.z - m_watch.m_position.z;

        if (dx * dx + dy * dy + dz * dz > WATCH_RADIUS * WATCH_RADIUS)
            continue;

        if (m_spawned_count < max_spawned)
            m_spawned[m_spawned_count++] = candidate;

        invoker.call_void(native_id::set_entity_as_mission_entity, candidate, true, true);

        if (m_watch.m_kind == spawn_kind::bodyguard)
            setup_bodyguard(candidate);

        m_watch.m_active = false;
        return;
    }
}

void spawner::setup_bodyguard(entity_ref ped)
{
    natives& invoker = natives::get();

    entity_ref player_ped = player::get().ped();

    if (!m_group_ready)
    {
        m_group = invoker.call<entity_ref>(native_id::create_group, 0);
        m_group_ready = m_group.valid();

        if (m_group_ready)
            invoker.call_void(native_id::set_ped_as_group_leader, player_ped, m_group, false);
    }

    if (m_group_ready)
        invoker.call_void(native_id::set_ped_as_group_member, ped, m_group);

    uint64_t relationship = invoker.call<uint64_t>(native_id::get_ped_relationship_group_hash, player_ped);
    if (relationship)
        invoker.call_void(native_id::set_ped_relationship_group_hash, ped, relationship);

    invoker.call_void(native_id::give_weapon_collection_to_ped, ped, joaat(BODYGUARD_LOADOUT), joaat("loadout"));

    // 5 lets the ped fight armed targets when unarmed, 46 keeps it fighting instead of fleeing, as in gta v
    invoker.call_void(native_id::set_ped_combat_attributes, ped, 5, true);
    invoker.call_void(native_id::set_ped_combat_attributes, ped, 46, true);
    invoker.call_void(native_id::set_ped_combat_ability, ped, 2);
    invoker.call_void(native_id::set_ped_keep_task, ped, true);
    invoker.call_void(native_id::set_entity_invincible, ped, m_bodyguard_invincible);
}

void spawner::spawn_last_vehicle()
{
    natives& invoker = natives::get();

    entity_ref last = vehicle::get().current();
    if (!last.valid())
    {
        console::get().log(log_level::warn, "no vehicle to copy yet, drive one first");
        return;
    }

    queue(spawn_kind::vehicle, invoker.call<uint64_t>(native_id::get_entity_model, last), VEHICLE_DISTANCE);
}

void spawner::spawn_nearby_vehicle()
{
    if (m_nearby_index < 0 || m_nearby_index >= m_nearby_count)
    {
        console::get().log(log_level::warn, "no vehicle model in that slot");
        return;
    }

    queue(spawn_kind::vehicle, m_nearby_models[m_nearby_index], VEHICLE_DISTANCE);
}

void spawner::clone_player()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    queue(spawn_kind::clone, invoker.call<uint64_t>(native_id::get_entity_model, ped), PED_DISTANCE);
}

void spawner::spawn_bodyguard()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    queue(spawn_kind::bodyguard, invoker.call<uint64_t>(native_id::get_entity_model, ped), PED_DISTANCE);
}

void spawner::delete_spawned()
{
    natives& invoker = natives::get();

    for (int32_t index = 0; index < m_spawned_count; ++index)
    {
        entity_ref handle = m_spawned[index];

        if (!invoker.call<bool>(native_id::does_entity_exist, handle))
            continue;

        invoker.call_void(native_id::set_entity_as_mission_entity, handle, true, true);
        invoker.call_void(native_id::delete_ped, &handle);
    }

    m_spawned_count = 0;
}

void spawner::apply_outfit()
{
    creation& learner = creation::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    uint32_t outfit = learner.outfit(m_outfit_index);

    if (!learner.learned(creation_kind::outfit) || outfit == 0)
    {
        console::get().log(log_level::warn, "no outfit learned for this slot yet, change clothes in game once");
        return;
    }

    captured_call replay = learner.call(creation_kind::outfit);
    if (replay.m_argc < 5)
        return;

    replay.m_args[0] = ped.m_low;
    replay.m_args[1] = ped.m_high;
    replay.m_args[2] = (replay.m_args[2] & 0xFFFFFFFF00000000ull) | outfit;

    invoke_raw(native_id::vi_request_ped_outfit_async, replay.m_args, replay.m_argc);
}

const char* spawner::describe_nearby(int32_t index)
{
    static char text[32];

    spawner& self = spawner::get();

    if (index < 0 || index >= self.m_nearby_count)
        return "none";

    snprintf(text, sizeof(text), "%d: %08X", index + 1, static_cast<uint32_t>(self.m_nearby_models[index]));
    return text;
}

const char* spawner::describe_outfit(int32_t index)
{
    static char text[32];

    creation& learner = creation::get();

    if (index < 0 || index >= learner.m_outfit_count)
        return learner.m_outfit_count ? "none" : "none learned";

    snprintf(text, sizeof(text), "%d: %08X", index + 1, learner.outfit(index));
    return text;
}