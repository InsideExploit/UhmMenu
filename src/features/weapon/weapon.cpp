#include <cmath>

#include "weapon.hpp"
#include "weapon_list.hpp"
#include "utils/creation/creation.hpp"
#include "utils/hash/hash.hpp"
#include "features/player/player.hpp"
#include "utils/console/console.hpp"

#define RAY_LENGTH 400.0f
#define DEG_TO_RAD 0.0174532925f
#define EXPLOSION_DAMAGE 1.0f
#define EXPLOSION_SHAKE 0.3f
#define FIRE_INTERVAL 6

weapon& weapon::get()
{
    static weapon instance;
    return instance;
}

bool weapon::init()
{
    return true;
}

void weapon::shutdown()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable)
        return;

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    if (m_infinite_clip_applied)
        invoker.call_void(native_id::set_ped_infinite_ammo_clip, ped, false);

    if (m_fire_blanks_applied)
        invoker.call_void(native_id::set_ped_chance_of_firing_blanks, ped, 0.0f, 0.0f);

    if (m_damage_modifier_applied)
        invoker.call_void(native_id::set_player_weapon_damage_modifier, invoker.call<int32_t>(native_id::get_player_index), 1.0f);
}

uint64_t weapon::current_hash(entity_ref ped)
{
    natives& invoker = natives::get();

    uint64_t hash = 0;
    bool has = invoker.call<bool>(native_id::get_current_ped_weapon, ped, &hash, 0, true);

    if (!has || hash == 0)
        hash = invoker.call<uint64_t>(native_id::get_ped_current_held_weapon, ped);

    return hash & 0xFFFFFFFFull;
}

bool weapon::aim_hit(entity_ref ped, vector3& hit)
{
    natives& invoker = natives::get();

    vector3 origin = invoker.call<vector3>(native_id::get_gameplay_cam_coord);
    vector3 rotation = invoker.call<vector3>(native_id::get_gameplay_cam_rot, 2);

    float pitch = rotation.x * DEG_TO_RAD;
    float yaw = rotation.z * DEG_TO_RAD;

    vector3 end = origin;
    end.x += -sinf(yaw) * cosf(pitch) * RAY_LENGTH;
    end.y += cosf(yaw) * cosf(pitch) * RAY_LENGTH;
    end.z += sinf(pitch) * RAY_LENGTH;

    // flags -1 probes everything, the player ped is skipped so the ray leaves the camera cleanly
    int32_t handle = invoker.call<int32_t>(native_id::start_expensive_synchronous_shape_test_los_probe, origin, end, -1, ped, 4);
    if (handle == 0)
        return false;

    uint64_t did_hit = 0;
    vector3 end_coords {};
    vector3 normal {};
    uint64_t entity[2] {};

    invoker.call<uint32_t>(native_id::get_shape_test_result, handle, &did_hit, &end_coords, &normal, entity, false);

    if ((did_hit & 0xFFFFFFFFull) == 0)
        return false;

    hit = end_coords;
    hit.pad = 0.0f;

    return true;
}

void weapon::tick()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    if (m_infinite_clip != m_infinite_clip_applied)
    {
        invoker.call_void(native_id::set_ped_infinite_ammo_clip, ped, m_infinite_clip);
        m_infinite_clip_applied = m_infinite_clip;
    }

    if (m_infinite_ammo)
    {
        uint64_t hash = current_hash(ped);

        if (hash != 0)
        {
            uint64_t ammo_type = invoker.call<uint64_t>(native_id::get_ped_ammo_type_from_weapon, ped, hash) & 0xFFFFFFFFull;

            if (ammo_type != 0)
            {
                uint64_t max_ammo = 0;
                invoker.call<bool>(native_id::get_max_ammo, ped, &max_ammo, hash);

                int32_t have = invoker.call<int32_t>(native_id::get_ped_ammo_by_type, ped, ammo_type);
                int32_t max_value = static_cast<int32_t>(max_ammo & 0xFFFFFFFFull);

                if (max_value > 0 && have < max_value)
                    invoker.call_void(native_id::set_ped_ammo_by_type, ped, ammo_type, max_value, 0u);
            }
        }
    }

    if (m_fire_blanks != m_fire_blanks_applied)
    {
        invoker.call_void(native_id::set_ped_chance_of_firing_blanks, ped, m_fire_blanks ? 1.0f : 0.0f, m_fire_blanks ? 1.0f : 0.0f);
        m_fire_blanks_applied = m_fire_blanks;
    }

    if (m_damage_modifier != m_damage_modifier_applied || (m_damage_modifier && m_damage_multiplier != m_damage_multiplier_applied))
    {
        int32_t index = invoker.call<int32_t>(native_id::get_player_index);
        invoker.call_void(native_id::set_player_weapon_damage_modifier, index, m_damage_modifier ? static_cast<float>(m_damage_multiplier) : 1.0f);
        m_damage_modifier_applied = m_damage_modifier;
        m_damage_multiplier_applied = m_damage_multiplier;
    }

    if (!m_explosive_ammo && !m_fire_ammo)
        return;

    bool shooting = invoker.call<bool>(native_id::is_ped_shooting, ped);

    // explosions fire once per trigger pull, fire spreads every few frames while the trigger is held
    bool explode_now = m_explosive_ammo && shooting && !m_was_shooting;
    bool burn_now = m_fire_ammo && shooting && (++m_fire_frame % FIRE_INTERVAL == 0);

    m_was_shooting = shooting;

    if (!explode_now && !burn_now)
        return;

    vector3 hit {};
    if (!aim_hit(ped, hit))
        return;

    if (explode_now)
        invoker.call_void(native_id::add_explosion, hit, m_explosion_type, EXPLOSION_DAMAGE, true, false, EXPLOSION_SHAKE);

    if (burn_now)
        invoker.call<int32_t>(native_id::start_script_fire, hit, 1.0f, "", 0.0f, 0);
}

void weapon::refill_current()
{
    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    bool done = natives::get().call<bool>(native_id::refill_ammo_in_current_ped_weapon, ped);
    (void)done;
}

void weapon::drop_current()
{
    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    natives::get().call<entity_ref>(native_id::make_ped_drop_weapon, ped, false, 0, false, false);
}

void weapon::remove_all_ammo()
{
    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    natives::get().call_void(native_id::remove_all_ped_ammo, ped);
}

void weapon::holster()
{
    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    natives::get().call_void(native_id::hide_ped_weapons, ped, 0, true);
}

const char* weapon::describe_weapon(int32_t index)
{
    if (index < 0 || index >= g_weapon_count)
        return "?";

    return g_weapons[index].m_label;
}

// hands a weapon over: through its loadout when the game data has one that holds just that weapon,
// otherwise through the async give item native once the game has shown how it calls it
static bool give_weapon(entity_ref ped, const weapon_entry& entry)
{
    natives& invoker = natives::get();

    if (entry.m_loadout)
    {
        invoker.call_void(native_id::give_weapon_collection_to_ped, ped, joaat(entry.m_loadout), joaat("loadout"));
        return true;
    }

    creation& learner = creation::get();
    if (!learner.learned(creation_kind::give_item))
        return false;

    captured_call replay = learner.call(creation_kind::give_item);
    if (replay.m_argc < 10)
        return false;

    // cells 2 to 7 form the 48 byte item block: the item hash sits at block offset 0x10, the count at 0x18
    replay.m_args[0] = ped.m_low;
    replay.m_args[1] = ped.m_high;
    replay.m_args[4] = (replay.m_args[4] & 0xFFFFFFFF00000000ull) | joaat(entry.m_spec);
    replay.m_args[5] = (replay.m_args[5] & 0xFFFFFFFF00000000ull) | 1ull;

    native_handler handler = invoker.find(native_id::vi_give_item_to_ped_async);
    if (!handler)
        return false;

    uint64_t result[2] = {};
    native_context context {};
    context.m_args = replay.m_args;
    context.m_result = result;
    context.m_arg_count = replay.m_argc;
    context.m_result_count = 1;
    handler(&context);

    return true;
}

void weapon::give_selected()
{
    entity_ref ped = player::get().ped();
    if (!ped.valid() || m_selected < 0 || m_selected >= g_weapon_count)
        return;

    const weapon_entry& entry = g_weapons[m_selected];

    if (!give_weapon(ped, entry))
        console::get().log(log_level::warn, "%s has no loadout and the game has not shown its give item call yet", entry.m_label);
}

void weapon::equip_selected()
{
    entity_ref ped = player::get().ped();
    if (!ped.valid() || m_selected < 0 || m_selected >= g_weapon_count)
        return;

    natives::get().call_void(native_id::set_current_ped_weapon, ped, joaat(g_weapons[m_selected].m_spec), true, 0, false, false, 0);
}

void weapon::give_all()
{
    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    for (int32_t index = 0; index < g_weapon_count; ++index)
        give_weapon(ped, g_weapons[index]);
}

void weapon::remove_all_weapons()
{
    natives& invoker = natives::get();

    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    uint64_t previous[2] = {};

    // the best weapon is removed until the inventory offers none, the guid is a 16 byte value
    for (int pass = 0; pass < 48; ++pass)
    {
        uint64_t guid[4] = {};
        invoker.call_void(native_id::get_best_ped_weapon_in_inventory, ped, false, guid, false);

        if ((guid[0] == 0 && guid[1] == 0) || (guid[0] == previous[0] && guid[1] == previous[1]))
            break;

        previous[0] = guid[0];
        previous[1] = guid[1];

        invoker.call<int32_t>(native_id::remove_weapon_from_ped_by_guid, ped, guid, joaat("DEFAULT"));
    }
}