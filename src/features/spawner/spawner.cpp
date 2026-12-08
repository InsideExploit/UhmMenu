#include <cstdio>
#include <cstring>

#include "spawner.hpp"
#include "features/player/player.hpp"
#include "features/vehicle/vehicle.hpp"
#include "utils/console/console.hpp"
#include "utils/creation/creation.hpp"
#include "utils/game/game.hpp"
#include "utils/hash/hash.hpp"

#define NEARBY_CAPACITY 24
#define MODEL_WAIT_FRAMES 600
#define SPAWN_WATCH_FRAMES 300
#define VEHICLE_DISTANCE 7.0f

// 1.0.2.1 offsets of the state the vehicle creator checks before it accepts a request
#define CREATION_ENABLED_RVA 0x0AA552D0
#define CREATION_POOL_RVA 0x0A922F10
#define SCRIPT_VEHICLE_COUNT_RVA 0x0A4ACA50
#define ARCHETYPE_LOOKUP_RVA 0x000BF810
#define CURRENT_SCRIPT_RVA 0x04F61E80
#define SCRIPT_BY_ID_RVA 0x04F61F30
#define SCRIPT_VEHICLE_BUDGET 0x65

using archetype_lookup_fn = void* (*)(uint64_t key, uint32_t* index, char flag);
using current_script_fn = void (*)(uint32_t* id);
using script_by_id_fn = uint8_t* (*)(uint32_t id);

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
    m_pending.m_active = false;
    m_watch.m_active = false;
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

    if (m_pending.m_active)
    {
        invoker.call_void(native_id::request_model, m_pending.m_model, false);

        bool loaded = invoker.call<bool>(native_id::has_model_loaded, m_pending.m_model);

        if (loaded)
        {
            fire(m_pending);
            m_pending.m_active = false;
        }
        else if (++m_pending.m_waited > MODEL_WAIT_FRAMES)
        {
            console::get().log(log_level::warn, "the game did not load model 0x%016llX in time, the spawn was dropped", m_pending.m_model);
            m_pending.m_active = false;
        }
    }

    if (m_watch.m_active)
        watch_spawn();
}

// looks for a vehicle of the requested model that was not there before the request went out
void spawner::watch_spawn()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    entity_ref found[NEARBY_CAPACITY];
    int32_t count = nearby(native_id::get_ped_nearby_vehicles, ped, found, NEARBY_CAPACITY);

    for (int32_t index = 0; index < count; ++index)
    {
        if (invoker.call<uint64_t>(native_id::get_entity_model, found[index]) != m_watch.m_model)
            continue;

        bool known = false;
        for (int32_t before = 0; before < m_watch.m_known_count; ++before)
            known |= m_watch.m_known[before].m_low == found[index].m_low && m_watch.m_known[before].m_high == found[index].m_high;

        if (known)
            continue;

        invoker.call_void(native_id::set_vehicle_on_ground_properly, found[index], true, 0, false);
        console::get().log(log_level::ok, "vehicle 0x%016llX spawned", m_watch.m_model);
        m_watch.m_active = false;
        return;
    }

    if (++m_watch.m_waited > SPAWN_WATCH_FRAMES)
    {
        console::get().log(log_level::warn, "the game accepted the request for 0x%016llX but no vehicle appeared nearby", m_watch.m_model);
        m_watch.m_active = false;
    }
}

void spawner::queue(uint64_t model)
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid() || model == 0)
        return;

    // one creation at a time, the menu shows the wait and further picks are ignored until the vehicle is there
    if (busy())
        return;

    if (!creation::get().learned(creation_kind::vehicle))
    {
        console::get().log(log_level::warn, "the game has not spawned a vehicle through its scripts yet, play a mission or world event first");
        return;
    }

    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, ped, true);
    vector3 forward = invoker.call<vector3>(native_id::get_entity_forward_vector, ped);

    // the ped origin sits above the ground, the vehicle is asked for at ground level and settled once it exists
    float above_ground = invoker.call<float>(native_id::get_entity_height_above_ground, ped, true);
    if (above_ground < 0.0f || above_ground > 50.0f)
        above_ground = 1.0f;

    m_pending.m_active = true;
    m_pending.m_model = model;
    m_pending.m_position = { position.x + forward.x * VEHICLE_DISTANCE, position.y + forward.y * VEHICLE_DISTANCE, position.z - above_ground + 0.5f, 0.0f };
    m_pending.m_heading = invoker.call<float>(native_id::get_entity_heading, ped);
    m_pending.m_waited = 0;
}

void spawner::fire(const pending_spawn& spawn)
{
    creation& learner = creation::get();

    captured_call replay = learner.call(creation_kind::vehicle);
    if (replay.m_argc < 14)
        return;

    // block layout: model +0x00, preset key +0x08, position +0x20, heading +0x30; cell 13 stays the game's type token
    // the preset key belongs to the vehicle that was captured, so it is cleared for any other model
    replay.m_args[0] = spawn.m_model;
    replay.m_args[1] = 0;
    replay.m_args[4] = pack_floats(spawn.m_position.x, spawn.m_position.y);
    replay.m_args[5] = replace_low(replay.m_args[5], spawn.m_position.z);
    replay.m_args[6] = replace_low(replay.m_args[6], spawn.m_heading);

    // remember the vehicles of this model already around so the new one can be told apart
    natives& invoker = natives::get();
    entity_ref found[NEARBY_CAPACITY];
    int32_t count = nearby(native_id::get_ped_nearby_vehicles, player::get().ped(), found, NEARBY_CAPACITY);

    m_watch.m_known_count = 0;

    for (int32_t index = 0; index < count; ++index)
    {
        if (invoker.call<uint64_t>(native_id::get_entity_model, found[index]) == spawn.m_model)
            m_watch.m_known[m_watch.m_known_count++] = found[index];
    }

    if (!learner.replay(creation_kind::vehicle, replay.m_args, replay.m_argc))
    {
        describe_gate(spawn.m_model);
        return;
    }

    m_watch.m_active = true;
    m_watch.m_model = spawn.m_model;
    m_watch.m_waited = 0;
}

// logs every condition the creator tests so a refusal can be traced to the one that failed
void spawner::describe_gate(uint64_t model)
{
    game& title = game::get();
    console& out = console::get();

    uint8_t* enabled = reinterpret_cast<uint8_t*>(title.rva_to_address(CREATION_ENABLED_RVA));
    uintptr_t* pool_slot = reinterpret_cast<uintptr_t*>(title.rva_to_address(CREATION_POOL_RVA));
    int32_t* count = reinterpret_cast<int32_t*>(title.rva_to_address(SCRIPT_VEHICLE_COUNT_RVA));
    auto lookup = reinterpret_cast<archetype_lookup_fn>(title.rva_to_address(ARCHETYPE_LOOKUP_RVA));
    auto current_script = reinterpret_cast<current_script_fn>(title.rva_to_address(CURRENT_SCRIPT_RVA));
    auto script_by_id = reinterpret_cast<script_by_id_fn>(title.rva_to_address(SCRIPT_BY_ID_RVA));

    if (!enabled || !pool_slot || !count || !lookup || !current_script || !script_by_id)
        return;

    out.field("creation enabled", "%u", *enabled);

    uint8_t* pool = reinterpret_cast<uint8_t*>(*pool_slot);
    if (pool)
    {
        int32_t used = *reinterpret_cast<int32_t*>(pool + 24);
        int32_t capacity = *reinterpret_cast<int32_t*>(pool + 28);
        int32_t pending = *reinterpret_cast<int32_t*>(pool + 100);
        out.field("creation pool", "%d of %d, %d pending", used, capacity, pending);
        out.field("vehicle budget", "%d + %d of %d", *count, pending + 1, SCRIPT_VEHICLE_BUDGET);
    }
    else
    {
        out.field("creation pool", "none");
    }

    uint32_t index = 0x3FFFFF;
    uint8_t* archetype = reinterpret_cast<uint8_t*>(lookup(model, &index, 0));
    if (archetype)
        out.field("archetype", "0x%p index 0x%X type %u", archetype, index, archetype[153] & 7);
    else
        out.field("archetype", "not found for 0x%016llX", model);

    uint32_t script = 0;
    current_script(&script);
    uint8_t* program = script ? script_by_id(script) : nullptr;
    if (program)
        out.field("current script", "0x%X state %u program 0x%p", script, program[836], *reinterpret_cast<void**>(program + 888));
    else
        out.field("current script", "0x%X without a program", script);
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

    uint64_t model = invoker.call<uint64_t>(native_id::get_entity_model, last);
    console::get().field("vehicle model", "0x%016llX", model);

    queue(model);
}

void spawner::spawn_model(uint64_t model)
{
    natives& invoker = natives::get();

    if (!invoker.call<bool>(native_id::is_model_valid, model))
    {
        console::get().log(log_level::warn, "the game does not know model 0x%016llX", model);
        return;
    }

    if (!invoker.call<bool>(native_id::is_model_a_vehicle, model))
    {
        console::get().log(log_level::warn, "model 0x%016llX is not a vehicle", model);
        return;
    }

    queue(model);
}

void spawner::spawn_named(const char* name)
{
    if (!name || !*name)
        return;

    uint64_t model = model_key(name);
    console::get().field("vehicle model", "%s = 0x%016llX", name, model);

    spawn_model(model);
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

    learner.replay(creation_kind::outfit, replay.m_args, replay.m_argc);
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