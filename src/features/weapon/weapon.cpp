#include <cmath>

#include "weapon.hpp"
#include "weapon_list.hpp"
#include "utils/creation/creation.hpp"
#include "utils/hash/hash.hpp"
#include "features/player/player.hpp"
#include "utils/console/console.hpp"
#include "utils/game/game.hpp"

#define RAY_LENGTH 400.0f
#define DEG_TO_RAD 0.0174532925f
#define EXPLOSION_DAMAGE 1.0f
#define EXPLOSION_SHAKE 0.3f
#define FIRE_INTERVAL 6
#define EQUIP_WAIT_FRAMES 300

// 1.0.2.1 offset of the explosion type count, types past it fall back to an empty record
#define EXPLOSION_COUNT_RVA 0x099AB9A8

// 1.0.2.1 offsets of the gates the give item creator checks before it accepts a request
#define ENTITY_FROM_REF_RVA 0x0526E340
#define INVENTORY_LOOKUP_RVA 0x004DD470
#define ITEM_DEFINITION_RVA 0x00081790
#define PED_REMOVED_RVA 0x04E59120

using entity_from_ref_fn = uint8_t* (*)(const entity_ref* reference);
using inventory_lookup_fn = void* (*)(uint32_t index);
using item_definition_fn = void* (*)(uint32_t key);
using ped_removed_fn = bool (*)(uint32_t index);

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

    if (m_equip_hash != 0)
        watch_equip(ped);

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
    {
        // the game only knows the types its explosion data defines, anything past the count is clamped
        uint16_t* count = reinterpret_cast<uint16_t*>(game::get().rva_to_address(EXPLOSION_COUNT_RVA));
        int32_t known = count ? *count : 0;

        if (known <= 0)
        {
            console::get().log(log_level::warn, "the game has no explosion types loaded yet");
            return;
        }

        if (m_explosion_type >= known)
            m_explosion_type = known - 1;

        console::get().field("explosion", "type %d of %d at %.1f %.1f %.1f", m_explosion_type, known, hit.x, hit.y, hit.z);
        invoker.call_void(native_id::add_explosion, hit, m_explosion_type, EXPLOSION_DAMAGE, true, false, EXPLOSION_SHAKE);
    }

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

// reports which of the give item creator's gates turned the request away
static void describe_give_gate(entity_ref ped, const weapon_entry& entry)
{
    game& title = game::get();
    console& out = console::get();

    auto entity_from_ref = reinterpret_cast<entity_from_ref_fn>(title.rva_to_address(ENTITY_FROM_REF_RVA));
    auto inventory_lookup = reinterpret_cast<inventory_lookup_fn>(title.rva_to_address(INVENTORY_LOOKUP_RVA));
    auto item_definition = reinterpret_cast<item_definition_fn>(title.rva_to_address(ITEM_DEFINITION_RVA));
    auto ped_removed = reinterpret_cast<ped_removed_fn>(title.rva_to_address(PED_REMOVED_RVA));

    if (!entity_from_ref || !inventory_lookup || !item_definition || !ped_removed)
        return;

    uint32_t key = joaat(entry.m_spec);
    out.field("item", "%s = 0x%08X", entry.m_spec, key);

    uint8_t* entity = entity_from_ref(&ped);
    if (!entity)
    {
        out.field("ped entity", "not found for 0x%016llX%016llX", ped.m_high, ped.m_low);
        return;
    }

    uint32_t index = *reinterpret_cast<uint32_t*>(entity + 156);
    out.field("ped entity", "0x%p index 0x%X removed %u inventory 0x%p", entity, index, ped_removed(index), inventory_lookup(index));

    void* definition = item_definition(key);
    if (definition)
        out.field("item definition", "0x%p", definition);
    else
        out.field("item definition", "the game has no item with that key");
}

// hands a weapon over through the game's own async give item call, falling back to a loadout that holds it
static bool give_weapon(entity_ref ped, const weapon_entry& entry)
{
    natives& invoker = natives::get();
    creation& learner = creation::get();
    console& out = console::get();

    uint32_t key = joaat(entry.m_spec);
    out.field("weapon", "%s = 0x%08X", entry.m_spec, key);

    if (learner.learned(creation_kind::give_item))
    {
        captured_call replay = learner.call(creation_kind::give_item);

        // cells 2 to 7 form the 48 byte item block: the item hash sits at block offset 0x10, the amount mode
        // at 0x18 and the amount at 0x1C stay as the game sent them so the weapon arrives with its default load
        if (replay.m_argc >= 10)
        {
            replay.m_args[0] = ped.m_low;
            replay.m_args[1] = ped.m_high;
            replay.m_args[4] = (replay.m_args[4] & 0xFFFFFFFF00000000ull) | key;

            if (learner.replay(creation_kind::give_item, replay.m_args, replay.m_argc) != nullptr)
                return true;

            describe_give_gate(ped, entry);
        }
    }
    else
    {
        out.log(log_level::warn, "the game has not shown its give item call yet");
    }

    if (!entry.m_loadout)
        return false;

    out.field("loadout", "%s", entry.m_loadout);
    invoker.call_void(native_id::give_weapon_collection_to_ped, ped, joaat(entry.m_loadout), joaat("loadout"));
    return true;
}

void weapon::give_and_equip(const weapon_entry& entry)
{
    entity_ref ped = player::get().ped();
    if (!ped.valid())
        return;

    if (m_equip_hash != 0)
        return;

    if (!give_weapon(ped, entry))
    {
        console::get().log(log_level::warn, "%s could not be given", entry.m_label);
        return;
    }

    m_equip_hash = joaat(entry.m_spec);
    m_equip_waited = 0;
}

void weapon::watch_equip(entity_ref ped)
{
    natives& invoker = natives::get();

    if (current_hash(ped) == m_equip_hash)
    {
        console::get().log(log_level::ok, "weapon 0x%08X equipped", m_equip_hash);
        m_equip_hash = 0;
        return;
    }

    invoker.call_void(native_id::set_current_ped_weapon, ped, static_cast<uint64_t>(m_equip_hash), true, 0, false, false, 0);

    if (++m_equip_waited >= EQUIP_WAIT_FRAMES)
    {
        console::get().log(log_level::warn, "weapon 0x%08X never showed up in hand", m_equip_hash);
        m_equip_hash = 0;
    }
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