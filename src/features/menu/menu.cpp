#include <Windows.h>
#include <Xinput.h>

#include <cstdio>
#include <cstring>

#include "menu.hpp"
#include "features/player/player.hpp"
#include "features/vehicle/vehicle.hpp"
#include "features/weapon/weapon.hpp"
#include "features/weapon/weapon_list.hpp"
#include "utils/creation/creation.hpp"
#include "features/spawner/spawner.hpp"
#include "features/spawner/vehicle_catalog.hpp"
#include "features/teleport/teleport.hpp"
#include "features/teleport/teleport_catalog.hpp"
#include "features/world/world.hpp"
#include "features/world/weather_list.hpp"
#include "utils/console/console.hpp"
#include "utils/controls/controls.hpp"
#include "utils/draw/draw.hpp"
#include "utils/gamepad/gamepad.hpp"
#include "utils/hash/hash.hpp"
#include "utils/natives/natives.hpp"

#define VISIBLE_ROWS 10
#define KEYBOARD_ROWS 4
#define KEYBOARD_COLUMNS 10
#define KEYBOARD_ACTIONS 2

// character rows of the on screen keyboard, the last row holds delete and done
static const char* g_keyboard_rows[KEYBOARD_ROWS] = { "abcdefghij", "klmnopqrst", "uvwxyz0123", "456789-._," };
static const char* g_keyboard_actions[KEYBOARD_ACTIONS] = { "DELETE", "DONE" };

static void heal_player()
{
    player::get().heal();
}

static void suicide_player()
{
    player::get().suicide();
}

static void clean_player()
{
    player::get().clean();
}

static void clear_wanted_level()
{
    player::get().clear_wanted();
}

static void max_wanted_level()
{
    player::get().max_wanted();
}

static void clear_suspects()
{
    player::get().clear_suspects();
}

static void set_wanted_level()
{
    player::get().set_wanted();
}

static void clear_player_tasks()
{
    player::get().clear_tasks();
}

static void fill_special_ability()
{
    player::get().fill_special();
}

static void push_everything()
{
    player::get().push_everything_away();
}

static void model_nearest_ped()
{
    player::get().use_nearest_ped_model();
}

static void model_aimed_ped()
{
    player::get().use_aimed_ped_model();
}

static void model_restore()
{
    player::get().restore_model();
}

static void vehicle_repair() { vehicle::get().repair(); }
static void vehicle_clean() { vehicle::get().clean(); }
static void vehicle_flip() { vehicle::get().flip_upright(); }
static void vehicle_boost() { vehicle::get().boost(); }
static void vehicle_stop() { vehicle::get().stop(); }
static void vehicle_explode() { vehicle::get().explode(); }
static void vehicle_remove() { vehicle::get().remove(); }
static void vehicle_enter_nearest() { vehicle::get().enter_nearest(); }
static void vehicle_open_doors() { vehicle::get().open_doors(); }
static void vehicle_close_doors() { vehicle::get().close_doors(); }
static void vehicle_lock_doors() { vehicle::get().lock_doors(); }
static void vehicle_unlock_doors() { vehicle::get().unlock_doors(); }
static void vehicle_windows_down() { vehicle::get().windows_down(); }
static void vehicle_burst_tyres() { vehicle::get().burst_tyres(); }
static void vehicle_fix_tyres() { vehicle::get().fix_tyres(); }

static void weapon_refill() { weapon::get().refill_current(); }
static void weapon_drop() { weapon::get().drop_current(); }
static void weapon_remove_ammo() { weapon::get().remove_all_ammo(); }
static void weapon_holster() { weapon::get().holster(); }
static void give_weapon_payload(uint64_t payload)
{
    int32_t category = static_cast<int32_t>(payload >> 16);
    int32_t entry = static_cast<int32_t>(payload & 0xFFFF);

    if (category < 0 || category >= g_weapon_category_count || entry < 0 || entry >= g_weapon_categories[category].m_count)
        return;

    weapon::get().give_and_equip(g_weapon_categories[category].m_entries[entry]);
}
static void weapon_remove_all() { weapon::get().remove_all_weapons(); }

static void spawn_last_vehicle() { spawner::get().spawn_last_vehicle(); }
static void spawn_model_payload(uint64_t model) { spawner::get().spawn_model(model); }
static void spawn_typed_name(const char* name) { spawner::get().spawn_named(name); }
static void spawn_custom_vehicle() { menu::get().begin_typing("MODEL NAME", &spawn_typed_name); }
static void wardrobe_apply() { spawner::get().apply_outfit(); }

static void set_time_morning()
{
    natives::get().call_void(native_id::set_clock_time, 8, 0, 0, false);
}

static void set_time_noon()
{
    natives::get().call_void(native_id::set_clock_time, 12, 0, 0, false);
}

static void set_time_evening()
{
    natives::get().call_void(native_id::set_clock_time, 19, 0, 0, false);
}

static void set_time_night()
{
    natives::get().call_void(native_id::set_clock_time, 23, 0, 0, false);
}

static void world_random_weather() { world::get().random_weather(); }
static void world_clear_area() { world::get().clear_area(); }
static void world_weather_payload(uint64_t payload) { world::get().set_weather(static_cast<int32_t>(payload)); }
static void teleport_waypoint() { teleport::get().to_waypoint(); }
static void teleport_forward() { teleport::get().forward(); }
static void teleport_typed(const char* text) { teleport::get().to_typed(text); }
static void teleport_coordinates() { menu::get().begin_typing("X, Y, Z", &teleport_typed); }
static void teleport_save() { teleport::get().save_slot(); }
static void teleport_load() { teleport::get().load_slot(); }

static void teleport_place_payload(uint64_t payload)
{
    int32_t category = static_cast<int32_t>(payload >> 16);
    int32_t entry = static_cast<int32_t>(payload & 0xFFFF);

    if (category < 0 || category >= g_place_category_count || entry < 0 || entry >= g_place_categories[category].m_count)
        return;

    const place_entry& place = g_place_categories[category].m_entries[entry];
    teleport::get().to_position({ place.m_x, place.m_y, place.m_z, 0.0f }, false);
}

static void request_unload()
{
    menu::get().m_unload_requested = true;
}

menu& menu::get()
{
    static menu instance;
    return instance;
}

bool menu::init()
{
    build();

    m_stack.clear();
    m_stack.push_back(&m_root);

    return true;
}

void menu::shutdown()
{
    m_open = false;
    m_stack.clear();
}

void menu::build()
{
    player& features = player::get();

    m_player_wanted.m_title = "WANTED";
    m_player_wanted.m_options =
    {
        { .m_label = "Never wanted", .m_toggle = &features.m_never_wanted, .m_description = "Keeps the wanted level at zero at all times" },
        { .m_label = "Police ignore player", .m_toggle = &features.m_police_ignore, .m_description = "The police no longer react to anything you do" },
        { .m_label = "Everyone ignores player", .m_toggle = &features.m_everyone_ignore, .m_description = "Peds and police ignore everything you do" },
        { .m_label = "Wanted level", .m_value = &features.m_wanted_level, .m_min = 0, .m_max = 5, .m_description = "Wanted level applied by the option below" },
        { .m_label = "Apply wanted level", .m_on_select = &set_wanted_level, .m_description = "Sets the wanted level chosen above" },
        { .m_label = "Lock wanted level", .m_toggle = &features.m_lock_wanted, .m_description = "Holds the wanted level where it is" },
        { .m_label = "Max wanted (5 stars)", .m_on_select = &max_wanted_level, .m_description = "Sets the highest wanted level" },
        { .m_label = "Clear wanted level", .m_on_select = &clear_wanted_level, .m_description = "Removes the current wanted level" },
        { .m_label = "Clear all suspects", .m_on_select = &clear_suspects, .m_description = "Clears every suspect the police are after" },
    };

    m_player_movement.m_title = "MOVEMENT";
    m_player_movement.m_options =
    {
        { .m_label = "Noclip (fly)", .m_toggle = &features.m_noclip, .m_description = "Fly through everything, steer with the sticks or WASD" },
        { .m_label = "Noclip speed", .m_value = &features.m_noclip_speed, .m_min = 1, .m_max = 10, .m_description = "How fast noclip moves" },
        { .m_label = "Run speed", .m_value = &features.m_run_speed, .m_min = 1, .m_max = 5, .m_description = "Running speed multiplier" },
        { .m_label = "Swim speed", .m_value = &features.m_swim_speed, .m_min = 1, .m_max = 5, .m_description = "Swimming speed multiplier" },
        { .m_label = "Super jump", .m_toggle = &features.m_super_jump, .m_description = "Jump far higher and further" },
        { .m_label = "Unlimited stamina", .m_toggle = &features.m_unlimited_stamina, .m_description = "Sprint and swim without getting tired" },
        { .m_label = "Unlimited breath underwater", .m_toggle = &features.m_unlimited_breath, .m_description = "Stay underwater as long as you like" },
        { .m_label = "No gravity", .m_toggle = &features.m_no_gravity, .m_description = "Gravity no longer pulls you down" },
        { .m_label = "No collision", .m_toggle = &features.m_no_collision, .m_description = "Walk through objects and vehicles" },
        { .m_label = "Ragdoll", .m_toggle = &features.m_ragdoll, .m_description = "Drops you into ragdoll" },
        { .m_label = "Drunk", .m_toggle = &features.m_drunk, .m_description = "Makes you stumble around drunk" },
        { .m_label = "Clear tasks", .m_on_select = &clear_player_tasks, .m_description = "Stops whatever you are doing right now" },
    };

    m_player_proofs.m_title = "PROOFS";
    m_player_proofs.m_options =
    {
        { .m_label = "Bullet proof", .m_toggle = &features.m_proof_bullet, .m_description = "Bullets do no damage" },
        { .m_label = "Fire proof", .m_toggle = &features.m_proof_fire, .m_description = "Fire does no damage" },
        { .m_label = "Explosion proof", .m_toggle = &features.m_proof_explosion, .m_description = "Explosions do no damage" },
        { .m_label = "Collision proof", .m_toggle = &features.m_proof_collision, .m_description = "Falls and crashes do no damage" },
        { .m_label = "Melee proof", .m_toggle = &features.m_proof_melee, .m_description = "Punches and melee weapons do no damage" },
        { .m_label = "Drown proof", .m_toggle = &features.m_proof_drown, .m_description = "Water does no damage" },
    };

    m_player_appearance.m_title = "MODEL CHANGER";
    m_player_appearance.m_options =
    {
        { .m_label = "Use nearest ped model", .m_on_select = &model_nearest_ped, .m_description = "Become the ped closest to you" },
        { .m_label = "Use aimed ped model", .m_on_select = &model_aimed_ped, .m_description = "Become the ped you are aiming at" },
        { .m_label = "Restore original model", .m_on_select = &model_restore, .m_description = "Go back to your own character" },
        { .m_label = "Invisible", .m_toggle = &features.m_invisible, .m_description = "Nobody can see you" },
        { .m_label = "Opacity", .m_value = &features.m_opacity, .m_min = 1, .m_max = 10, .m_description = "How visible you are, 10 is fully visible" },
    };

    m_player_wardrobe.m_title = "WARDROBE";
    m_player_wardrobe.m_options =
    {
        { .m_label = "Outfit", .m_value = &spawner::get().m_outfit_index, .m_min = 0, .m_max = creation::max_outfits - 1, .m_describe = &spawner::describe_outfit, .m_description = "An outfit the game has put on you so far" },
        { .m_label = "Apply outfit", .m_on_select = &wardrobe_apply, .m_description = "Wears the outfit chosen above" },
    };

    m_player.m_title = "PLAYER";
    m_player.m_options =
    {
        { .m_label = "God mode", .m_toggle = &features.m_god_mode, .m_description = "You cannot be hurt" },
        { .m_label = "Auto heal", .m_toggle = &features.m_auto_heal, .m_description = "Heals you whenever you lose health" },
        { .m_label = "Fast health regen", .m_toggle = &features.m_fast_regen, .m_description = "Health comes back much faster" },
        { .m_label = "Unlimited special ability", .m_toggle = &features.m_unlimited_special, .m_description = "The special ability never runs out" },
        { .m_label = "Forcefield", .m_toggle = &features.m_forcefield, .m_description = "Pushes peds and vehicles away from you" },
        { .m_label = "Show player info", .m_toggle = &features.m_show_info, .m_description = "Shows your position and health on screen" },
        { .m_label = "Wanted", .m_child = &m_player_wanted, .m_description = "Wanted level options" },
        { .m_label = "Movement", .m_child = &m_player_movement, .m_description = "Speed, jumping, noclip and more" },
        { .m_label = "Proofs", .m_child = &m_player_proofs, .m_description = "Immunity to each kind of damage" },
        { .m_label = "Model changer", .m_child = &m_player_appearance, .m_description = "Play as another ped" },
        { .m_label = "Wardrobe", .m_child = &m_player_wardrobe, .m_description = "Outfits the game has given you" },
        { .m_label = "Heal", .m_on_select = &heal_player, .m_description = "Restores your health" },
        { .m_label = "Fill special ability", .m_on_select = &fill_special_ability, .m_description = "Fills the special ability bar" },
        { .m_label = "Push everything away", .m_on_select = &push_everything, .m_description = "Throws everything near you away" },
        { .m_label = "Clean", .m_on_select = &clean_player, .m_description = "Removes dirt and blood from you" },
        { .m_label = "Suicide", .m_on_select = &suicide_player, .m_description = "Kills you instantly" },
    };

    vehicle& cars = vehicle::get();

    m_vehicle_doors.m_title = "DOORS";
    m_vehicle_doors.m_options =
    {
        { .m_label = "Open all doors", .m_on_select = &vehicle_open_doors, .m_description = "Opens every door of your vehicle" },
        { .m_label = "Close all doors", .m_on_select = &vehicle_close_doors, .m_description = "Closes every door of your vehicle" },
        { .m_label = "Lock doors", .m_on_select = &vehicle_lock_doors, .m_description = "Nobody can open the doors" },
        { .m_label = "Unlock doors", .m_on_select = &vehicle_unlock_doors, .m_description = "The doors can be opened again" },
        { .m_label = "Roll windows down", .m_on_select = &vehicle_windows_down, .m_description = "Rolls every window down" },
    };

    m_vehicle_lights.m_title = "LIGHTS";
    m_vehicle_lights.m_options =
    {
        { .m_label = "Lights on", .m_toggle = &cars.m_lights_on, .m_description = "Keeps the lights on" },
        { .m_label = "Full beam", .m_toggle = &cars.m_fullbeam, .m_description = "High beam headlights" },
        { .m_label = "Interior light", .m_toggle = &cars.m_interior_light, .m_description = "Lights up the interior" },
        { .m_label = "Hazard indicators", .m_toggle = &cars.m_indicators, .m_description = "Flashes both indicators" },
        { .m_label = "Alarm", .m_toggle = &cars.m_alarm, .m_description = "Sounds the alarm" },
    };

    m_vehicle_performance.m_title = "PERFORMANCE";
    m_vehicle_performance.m_options =
    {
        { .m_label = "Power multiplier", .m_value = &cars.m_power, .m_min = 1, .m_max = 20, .m_description = "Engine power multiplier" },
        { .m_label = "Top speed bonus (x10 %)", .m_value = &cars.m_top_speed, .m_min = -5, .m_max = 50, .m_description = "Top speed increase in steps of 10 percent" },
        { .m_label = "Speed limit (x20 km/h)", .m_value = &cars.m_max_speed, .m_min = 0, .m_max = 20, .m_description = "Caps the speed in steps of 20 km/h, 0 is no limit" },
        { .m_label = "Boost forward", .m_on_select = &vehicle_boost, .m_description = "Launches the vehicle forward" },
        { .m_label = "Stop instantly", .m_on_select = &vehicle_stop, .m_description = "Stops the vehicle dead" },
        { .m_label = "Handbrake", .m_toggle = &cars.m_handbrake, .m_description = "Holds the handbrake" },
        { .m_label = "Burnout", .m_toggle = &cars.m_burnout, .m_description = "Spins the wheels in place" },
        { .m_label = "No gravity", .m_toggle = &cars.m_no_gravity, .m_description = "The vehicle no longer falls" },
    };

    m_vehicle.m_title = "VEHICLE";
    m_vehicle.m_options =
    {
        { .m_label = "Spawner", .m_child = &m_vehicle_spawner, .m_description = "Spawn any vehicle in the game" },
        { .m_label = "God mode", .m_toggle = &cars.m_god_mode, .m_description = "The vehicle cannot be damaged" },
        { .m_label = "Auto repair", .m_toggle = &cars.m_auto_repair, .m_description = "Repairs damage as soon as it happens" },
        { .m_label = "Engine always on", .m_toggle = &cars.m_engine_always_on, .m_description = "The engine never turns off" },
        { .m_label = "Marked as stolen", .m_toggle = &cars.m_stolen, .m_description = "Flags the vehicle as stolen" },
        { .m_label = "Dirt level", .m_value = &cars.m_dirt, .m_min = 0, .m_max = 10, .m_description = "How dirty the vehicle is" },
        { .m_label = "Performance", .m_child = &m_vehicle_performance, .m_description = "Power, speed and handling" },
        { .m_label = "Doors", .m_child = &m_vehicle_doors, .m_description = "Doors and windows" },
        { .m_label = "Lights", .m_child = &m_vehicle_lights, .m_description = "Lights and alarm" },
        { .m_label = "Repair", .m_on_select = &vehicle_repair, .m_description = "Fixes all damage" },
        { .m_label = "Clean", .m_on_select = &vehicle_clean, .m_description = "Washes the vehicle" },
        { .m_label = "Flip upright", .m_on_select = &vehicle_flip, .m_description = "Puts the vehicle back on its wheels" },
        { .m_label = "Burst tyres", .m_on_select = &vehicle_burst_tyres, .m_description = "Pops every tyre" },
        { .m_label = "Fix tyres", .m_on_select = &vehicle_fix_tyres, .m_description = "Repairs every tyre" },
        { .m_label = "Enter nearest vehicle", .m_on_select = &vehicle_enter_nearest, .m_description = "Puts you in the closest vehicle" },
        { .m_label = "Explode", .m_on_select = &vehicle_explode, .m_description = "Blows the vehicle up" },
        { .m_label = "Delete", .m_on_select = &vehicle_remove, .m_description = "Removes the vehicle" },
    };

    weapon& guns = weapon::get();

    m_weapon_categories.m_title = "WEAPONS";
    m_weapon_category_pages.resize(g_weapon_category_count);

    for (int32_t index = 0; index < g_weapon_category_count; ++index)
    {
        const weapon_category& category = g_weapon_categories[index];
        submenu& page = m_weapon_category_pages[index];

        page.m_title = category.m_title;

        for (int32_t entry = 0; entry < category.m_count; ++entry)
        {
            menu_option option;
            option.m_label = category.m_entries[entry].m_label;
            option.m_payload = (static_cast<uint64_t>(index) << 16) | static_cast<uint64_t>(entry);
            option.m_on_payload = &give_weapon_payload;
            option.m_description = "Gives you this weapon and puts it in your hands";
            page.m_options.push_back(option);
        }

        m_weapon_categories.m_options.push_back({ .m_label = category.m_label, .m_child = &page, .m_description = "Weapons of this class" });
    }

    m_weapon_categories.m_options.push_back({ .m_label = "Remove all weapons", .m_on_select = &weapon_remove_all, .m_description = "Takes every weapon away" });

    m_vehicle_spawner.m_title = "SPAWNER";
    m_vehicle_spawner.m_options =
    {
        { .m_label = "Categories", .m_child = &m_vehicle_categories, .m_description = "Every vehicle in the game, sorted by class" },
        { .m_label = "Spawn by model name", .m_on_select = &spawn_custom_vehicle, .m_description = "Type a model name on the keyboard" },
        { .m_label = "Spawn my last vehicle again", .m_on_select = &spawn_last_vehicle, .m_description = "Spawns another copy of the vehicle you drove last" },
    };

    // one page per category of the game's vehicle collection, every row spawns its model
    m_vehicle_categories.m_title = "CATEGORIES";
    m_vehicle_category_pages.resize(g_vehicle_category_count);

    for (int32_t index = 0; index < g_vehicle_category_count; ++index)
    {
        const vehicle_category& category = g_vehicle_categories[index];
        submenu& page = m_vehicle_category_pages[index];

        page.m_title = category.m_title;

        for (int32_t entry = 0; entry < category.m_count; ++entry)
        {
            menu_option option;
            option.m_label = category.m_entries[entry].m_label;
            option.m_payload = model_key(category.m_entries[entry].m_name);
            option.m_on_payload = &spawn_model_payload;
            option.m_description = "Spawns this vehicle in front of you";
            page.m_options.push_back(option);
        }

        m_vehicle_categories.m_options.push_back({ .m_label = category.m_label, .m_child = &page, .m_description = "Vehicles of this class" });
    }

    m_weapon.m_title = "WEAPON";
    m_weapon.m_options =
    {
        { .m_label = "Infinite clip (no reload)", .m_toggle = &guns.m_infinite_clip, .m_description = "Never reload" },
        { .m_label = "Infinite ammo", .m_toggle = &guns.m_infinite_ammo, .m_description = "Ammo never runs out" },
        { .m_label = "Explosive ammo", .m_toggle = &guns.m_explosive_ammo, .m_description = "Every shot explodes" },
        { .m_label = "Explosion type", .m_value = &guns.m_explosion_type, .m_min = 0, .m_max = 80, .m_description = "Explosion used by explosive ammo" },
        { .m_label = "Fire ammo", .m_toggle = &guns.m_fire_ammo, .m_description = "Shots set things on fire" },
        { .m_label = "Damage multiplier (experimental)", .m_toggle = &guns.m_damage_modifier, .m_description = "Multiplies the damage of your shots" },
        { .m_label = "Damage x", .m_value = &guns.m_damage_multiplier, .m_min = 1, .m_max = 100, .m_description = "Damage multiplier value" },
        { .m_label = "Fire blanks", .m_toggle = &guns.m_fire_blanks, .m_description = "Shots do no damage" },
        { .m_label = "Refill current weapon", .m_on_select = &weapon_refill, .m_description = "Fills the ammo of the weapon in hand" },
        { .m_label = "Drop current weapon", .m_on_select = &weapon_drop, .m_description = "Drops the weapon in hand" },
        { .m_label = "Holster weapon", .m_on_select = &weapon_holster, .m_description = "Puts the weapon away" },
        { .m_label = "Remove all ammo", .m_on_select = &weapon_remove_ammo, .m_description = "Empties every weapon" },
        { .m_label = "Weapons", .m_child = &m_weapon_categories, .m_description = "Give and equip weapons by class" },
    };

    teleport& warp = teleport::get();

    m_teleport_places.m_title = "PLACES";
    m_teleport_place_pages.resize(g_place_category_count);

    for (int32_t index = 0; index < g_place_category_count; ++index)
    {
        const place_category& category = g_place_categories[index];
        submenu& page = m_teleport_place_pages[index];

        page.m_title = category.m_title;

        for (int32_t entry = 0; entry < category.m_count; ++entry)
        {
            menu_option option;
            option.m_label = category.m_entries[entry].m_label;
            option.m_payload = (static_cast<uint64_t>(index) << 16) | static_cast<uint64_t>(entry);
            option.m_on_payload = &teleport_place_payload;
            option.m_description = "Teleports you to the entrance of this place";
            page.m_options.push_back(option);
        }

        m_teleport_places.m_options.push_back({ .m_label = category.m_label, .m_child = &page, .m_description = "Places of this kind" });
    }

    m_teleport.m_title = "TELEPORT";
    m_teleport.m_options =
    {
        { .m_label = "Teleport to waypoint", .m_on_select = &teleport_waypoint, .m_description = "Takes you to the waypoint set on the map" },
        { .m_label = "Teleport forward", .m_on_select = &teleport_forward, .m_description = "Moves you ten meters ahead, through anything" },
        { .m_label = "Teleport to coordinates", .m_on_select = &teleport_coordinates, .m_description = "Type x, y and optionally z" },
        { .m_label = "Position slot", .m_value = &warp.m_slot, .m_min = 0, .m_max = teleport::max_slots - 1, .m_describe = &teleport::describe_slot, .m_description = "Slot used by the two options below" },
        { .m_label = "Save position to slot", .m_on_select = &teleport_save, .m_description = "Remembers where you stand in the chosen slot" },
        { .m_label = "Teleport to slot", .m_on_select = &teleport_load, .m_description = "Takes you back to the position in the chosen slot" },
        { .m_label = "Places", .m_child = &m_teleport_places, .m_description = "Named places of Leonida by kind" },
    };

    world& earth = world::get();

    m_world_time.m_title = "TIME";
    m_world_time.m_options =
    {
        { .m_label = "Hour", .m_value = &earth.m_hour, .m_min = 0, .m_max = 23, .m_description = "Hour of the day, moving it sets the clock" },
        { .m_label = "Minute", .m_value = &earth.m_minute, .m_min = 0, .m_max = 59, .m_description = "Minute of the hour, moving it sets the clock" },
        { .m_label = "Freeze time", .m_toggle = &earth.m_freeze_time, .m_description = "Stops the clock" },
        { .m_label = "Time scale", .m_value = &earth.m_time_scale, .m_min = 1, .m_max = 10, .m_describe = &world::describe_tenths, .m_description = "Speed of the game, below x1.0 is slow motion" },
        { .m_label = "Morning", .m_on_select = &set_time_morning, .m_description = "Sets the clock to 8 in the morning" },
        { .m_label = "Noon", .m_on_select = &set_time_noon, .m_description = "Sets the clock to 12" },
        { .m_label = "Evening", .m_on_select = &set_time_evening, .m_description = "Sets the clock to 7 in the evening" },
        { .m_label = "Night", .m_on_select = &set_time_night, .m_description = "Sets the clock to 11 at night" },
    };

    m_world_weather_types.m_title = "WEATHER TYPES";

    for (int32_t index = 0; index < g_weather_count; ++index)
    {
        menu_option option;
        option.m_label = g_weather_types[index].m_label;
        option.m_payload = static_cast<uint64_t>(index);
        option.m_on_payload = &world_weather_payload;
        option.m_description = "Switches the weather to this type right away";
        m_world_weather_types.m_options.push_back(option);
    }

    m_world_weather.m_title = "WEATHER";
    m_world_weather.m_options =
    {
        { .m_label = "Weather type", .m_child = &m_world_weather_types, .m_description = "Pick a weather type" },
        { .m_label = "Freeze weather", .m_toggle = &earth.m_freeze_weather, .m_description = "Keeps the current weather from changing" },
        { .m_label = "Random weather", .m_on_select = &world_random_weather, .m_description = "Hands the weather back to the game" },
        { .m_label = "Snow (experimental)", .m_toggle = &earth.m_snow, .m_description = "Forces the snow level the renderer reads" },
        { .m_label = "Rain level", .m_value = &earth.m_rain, .m_min = 0, .m_max = 10, .m_describe = &world::describe_tenths, .m_description = "How hard it rains" },
        { .m_label = "Wind speed", .m_value = &earth.m_wind, .m_min = 0, .m_max = 30, .m_description = "Wind speed in meters per second" },
    };

    m_world_population.m_title = "TRAFFIC AND PEDS";
    m_world_population.m_options =
    {
        { .m_label = "Ped density", .m_value = &earth.m_ped_density, .m_min = 0, .m_max = 10, .m_describe = &world::describe_tenths, .m_description = "How many people walk around, x1.0 is normal" },
        { .m_label = "Vehicle density", .m_value = &earth.m_vehicle_density, .m_min = 0, .m_max = 10, .m_describe = &world::describe_tenths, .m_description = "How much traffic there is, x1.0 is normal" },
        { .m_label = "Parked vehicle density", .m_value = &earth.m_parked_density, .m_min = 0, .m_max = 10, .m_describe = &world::describe_tenths, .m_description = "How many parked cars there are, x1.0 is normal" },
        { .m_label = "Random boats", .m_toggle = &earth.m_random_boats, .m_description = "Boats appear on the water" },
        { .m_label = "Random trains", .m_toggle = &earth.m_random_trains, .m_description = "Trains run on the tracks" },
        { .m_label = "Random cops", .m_toggle = &earth.m_random_cops, .m_description = "Police patrol the streets" },
    };

    m_world.m_title = "WORLD";
    m_world.m_options =
    {
        { .m_label = "Time", .m_child = &m_world_time, .m_description = "Clock, freeze time and time scale" },
        { .m_label = "Weather", .m_child = &m_world_weather, .m_description = "Weather types, rain, wind and snow" },
        { .m_label = "Traffic and peds", .m_child = &m_world_population, .m_description = "Population density, boats, trains and cops" },
        { .m_label = "Gravity level", .m_value = &earth.m_gravity, .m_min = 0, .m_max = 3, .m_description = "0 is normal, higher is lighter" },
        { .m_label = "Clear area around you", .m_on_select = &world_clear_area, .m_description = "Removes peds, vehicles and objects within 200 meters" },
    };

    m_settings.m_title = "SETTINGS";
    m_settings.m_options =
    {
        { .m_label = "Trace native calls", .m_toggle = &natives::get().m_trace, .m_description = "Logs every native the menu calls to the console" },
        { .m_label = "Unload menu", .m_on_select = &request_unload, .m_description = "Removes the menu from the game" },
    };

    m_root.m_title = "HOME";
    m_root.m_options =
    {
        { .m_label = "Player", .m_child = &m_player, .m_description = "Health, wanted level, movement and model" },
        { .m_label = "Vehicle", .m_child = &m_vehicle, .m_description = "Options for the vehicle you are in and the spawner" },
        { .m_label = "Weapon", .m_child = &m_weapon, .m_description = "Ammo, damage and the weapon list" },
        { .m_label = "Teleport", .m_child = &m_teleport, .m_description = "Waypoint, coordinates, saved positions and places" },
        { .m_label = "World", .m_child = &m_world, .m_description = "Time, weather, traffic and gravity" },
        { .m_label = "Settings", .m_child = &m_settings, .m_description = "Menu settings and unloading" },
    };
}

submenu* menu::current()
{
    if (m_stack.empty())
        return nullptr;

    return m_stack.back();
}

bool menu::key_pressed(int key)
{
    if (key < 0 || key >= 256)
        return false;

    bool down = (GetAsyncKeyState(key) & 0x8000) != 0;
    bool pressed = down && !m_key_state[key];

    m_key_state[key] = down;

    return pressed;
}

void menu::open()
{
    m_open = true;
    draw::get().refresh_aspect();

    natives& invoker = natives::get();

    entity_ref player = invoker.call<entity_ref>(native_id::player_ped_id);
    vector3 position = invoker.call<vector3>(native_id::get_entity_coords, player, true);
    int32_t health = invoker.call<int32_t>(native_id::get_entity_health, player);
}

void menu::close()
{
    m_open = false;
    m_typing = false;
    draw::get().clear_status_text();
}

void menu::begin_typing(const char* title, void (*on_typed)(const char*))
{
    m_typing = true;
    m_typing_title = title;
    m_on_typed = on_typed;
    m_typed_length = 0;
    m_typed[0] = 0;
    m_key_row = 0;
    m_key_column = 0;
}

void menu::type_character(char character)
{
    if (m_typed_length >= static_cast<int>(sizeof(m_typed)) - 1)
        return;

    m_typed[m_typed_length++] = character;
    m_typed[m_typed_length] = 0;
}

void menu::finish_typing(bool accepted)
{
    m_typing = false;

    if (accepted && m_typed_length > 0 && m_on_typed)
        m_on_typed(m_typed);
}

void menu::handle_typing()
{
    gamepad& pad = gamepad::get();

    // letters, digits and the minus key type straight from a real keyboard
    for (int key = 'A'; key <= 'Z'; ++key)
    {
        if (key_pressed(key))
            type_character(static_cast<char>(key + 32));
    }

    for (int key = '0'; key <= '9'; ++key)
    {
        if (key_pressed(key))
            type_character(static_cast<char>(key));
    }

    if (key_pressed(VK_OEM_MINUS) || key_pressed(VK_SUBTRACT))
        type_character('-');

    if (key_pressed(VK_OEM_PERIOD) || key_pressed(VK_DECIMAL))
        type_character('.');

    if (key_pressed(VK_OEM_COMMA))
        type_character(',');

    if (key_pressed(VK_ESCAPE))
    {
        finish_typing(false);
        return;
    }

    if (key_pressed(VK_RETURN) || pad.pressed(XINPUT_GAMEPAD_X))
    {
        finish_typing(true);
        return;
    }

    bool erase = key_pressed(VK_BACK) || pad.pressed(XINPUT_GAMEPAD_B);
    bool up = key_pressed(VK_UP) || pad.pressed(XINPUT_GAMEPAD_DPAD_UP);
    bool down = key_pressed(VK_DOWN) || pad.pressed(XINPUT_GAMEPAD_DPAD_DOWN);
    bool left = key_pressed(VK_LEFT) || pad.pressed(XINPUT_GAMEPAD_DPAD_LEFT);
    bool right = key_pressed(VK_RIGHT) || pad.pressed(XINPUT_GAMEPAD_DPAD_RIGHT);
    bool press = pad.pressed(XINPUT_GAMEPAD_A) && !pad.down(XINPUT_GAMEPAD_RIGHT_SHOULDER);

    if (erase)
    {
        if (m_typed_length == 0)
        {
            finish_typing(false);
            return;
        }

        m_typed[--m_typed_length] = 0;
    }

    int rows = KEYBOARD_ROWS + 1;

    if (up)
        m_key_row = (m_key_row + rows - 1) % rows;

    if (down)
        m_key_row = (m_key_row + 1) % rows;

    int columns = m_key_row < KEYBOARD_ROWS ? static_cast<int>(strlen(g_keyboard_rows[m_key_row])) : KEYBOARD_ACTIONS;

    if (m_key_column >= columns)
        m_key_column = columns - 1;

    if (left)
        m_key_column = (m_key_column + columns - 1) % columns;

    if (right)
        m_key_column = (m_key_column + 1) % columns;

    if (!press)
        return;

    if (m_key_row < KEYBOARD_ROWS)
    {
        type_character(g_keyboard_rows[m_key_row][m_key_column]);
        return;
    }

    if (m_key_column == 0)
    {
        if (m_typed_length > 0)
            m_typed[--m_typed_length] = 0;

        return;
    }

    finish_typing(true);
}

void menu::tick()
{
    if (m_unload_requested)
    {
        if (!m_restored)
        {
            player::get().shutdown();
            vehicle::get().shutdown();
            weapon::get().shutdown();
            world::get().shutdown();
            teleport::get().shutdown();
            m_restored = true;
        }

        return;
    }

    handle_input();
    player::get().tick();
    vehicle::get().tick();
    weapon::get().tick();
    spawner::get().tick();
    world::get().tick();
    teleport::get().tick();

    if (m_open)
    {
        controls::get().block_menu_actions();

        if (controls::get().m_probe)
            controls::get().probe();

        render();

        if (m_typing)
            render_keyboard();
    }

    player::get().draw_info();
}

void menu::handle_input()
{
    gamepad& pad = gamepad::get();
    pad.update();

    // right bumper plus the a face button on the controller, VK_F4 on the keyboard
    // the combo fires on the frame both buttons are down for the first time, whichever one lands first
    bool combo = pad.down(XINPUT_GAMEPAD_RIGHT_SHOULDER) && pad.down(XINPUT_GAMEPAD_A);
    bool toggle = key_pressed(VK_F4) || (combo && !m_combo_held);
    m_combo_held = combo;

    if (toggle)
    {
        if (m_open)
            close();
        else
            open();

        return;
    }

    if (!m_open)
        return;

    if (m_typing)
    {
        handle_typing();
        return;
    }

    submenu* page = current();
    if (!page || page->m_options.empty())
        return;

    int count = static_cast<int>(page->m_options.size());

    bool up = key_pressed(VK_UP) || key_pressed(VK_NUMPAD8) || pad.pressed(XINPUT_GAMEPAD_DPAD_UP);
    bool down = key_pressed(VK_DOWN) || key_pressed(VK_NUMPAD2) || pad.pressed(XINPUT_GAMEPAD_DPAD_DOWN);
    bool left = key_pressed(VK_LEFT) || key_pressed(VK_NUMPAD4) || pad.pressed(XINPUT_GAMEPAD_DPAD_LEFT);
    bool right = key_pressed(VK_RIGHT) || key_pressed(VK_NUMPAD6) || pad.pressed(XINPUT_GAMEPAD_DPAD_RIGHT);
    bool back = key_pressed(VK_BACK) || key_pressed(VK_NUMPAD0) || pad.pressed(XINPUT_GAMEPAD_B);
    bool select = key_pressed(VK_RETURN) || key_pressed(VK_NUMPAD5) || (pad.pressed(XINPUT_GAMEPAD_A) && !pad.down(XINPUT_GAMEPAD_RIGHT_SHOULDER));

    if (up)
        page->m_selected = (page->m_selected + count - 1) % count;

    if (down)
        page->m_selected = (page->m_selected + 1) % count;

    menu_option& selected = page->m_options[page->m_selected];

    if (selected.m_value)
    {
        if (left)
            *selected.m_value = *selected.m_value > selected.m_min ? *selected.m_value - 1 : selected.m_max;

        if (right)
            *selected.m_value = *selected.m_value < selected.m_max ? *selected.m_value + 1 : selected.m_min;
    }

    if (back)
    {
        if (m_stack.size() > 1)
            m_stack.pop_back();
        else
            close();

        return;
    }

    if (!select)
        return;

    menu_option& option = page->m_options[page->m_selected];

    if (option.m_child)
    {
        m_stack.push_back(option.m_child);
        return;
    }

    if (option.m_toggle)
        *option.m_toggle = !*option.m_toggle;

    if (option.m_on_select)
        option.m_on_select();

    if (option.m_on_payload)
        option.m_on_payload(option.m_payload);
}

void menu::render()
{
    submenu* page = current();
    if (!page || page->m_options.empty())
        return;

    draw& painter = draw::get();

    float x = 0.03f;
    float y = 0.08f;
    float width = 0.22f;
    float banner = 0.07f;
    float row = 0.034f;
    float pad = 0.006f;
    float text_height = row * 0.7f;

    color red = { 200, 20, 30, 240 };
    color white = { 255, 255, 255, 255 };

    painter.rect(x, y, width, banner, red);
    painter.text("UhmMenu", x + width * 0.5f, y + (banner - banner * 0.55f) * 0.5f, banner * 0.55f, white, text_align::center);

    painter.rect(x, y + banner, width, row, { 0, 0, 0, 230 });

    int count = static_cast<int>(page->m_options.size());

    // keep the selection inside the visible window of VISIBLE_ROWS rows
    int visible = count < VISIBLE_ROWS ? count : VISIBLE_ROWS;

    if (page->m_selected < page->m_scroll)
        page->m_scroll = page->m_selected;

    if (page->m_selected >= page->m_scroll + visible)
        page->m_scroll = page->m_selected - visible + 1;

    if (page->m_scroll > count - visible)
        page->m_scroll = count - visible;

    if (page->m_scroll < 0)
        page->m_scroll = 0;

    char counter[32];
    snprintf(counter, sizeof(counter), "%d / %d", page->m_selected + 1, count);

    painter.text(page->m_title, x + pad, y + banner + (row - text_height) * 0.5f, text_height, white);
    painter.text(counter, x + width - pad, y + banner + (row - text_height) * 0.5f, text_height, white, text_align::right);

    float rows_top = y + banner + row;

    painter.rect(x, rows_top, width, row * visible, { 0, 0, 0, 170 });
    painter.rect(x, rows_top + row * (page->m_selected - page->m_scroll), width, row, { 200, 20, 30, 230 });

    for (int slot = 0; slot < visible; ++slot)
    {
        int index = page->m_scroll + slot;
        menu_option& option = page->m_options[index];
        float line_y = rows_top + row * slot + (row - text_height) * 0.5f;
        color tint = index == page->m_selected ? white : color { 230, 230, 230, 255 };

        painter.text(option.m_label, x + pad, line_y, text_height, tint);

        if (option.m_child)
            painter.text(">", x + width - pad, line_y, text_height, tint, text_align::right);
        else if (option.m_value)
        {
            char value[64];
            if (option.m_describe)
                snprintf(value, sizeof(value), "< %s >", option.m_describe(*option.m_value));
            else
                snprintf(value, sizeof(value), "< %d >", *option.m_value);
            painter.text(value, x + width - pad, line_y, text_height, tint, text_align::right);
        }
        else if (option.m_toggle)
            painter.text(*option.m_toggle ? "ON" : "OFF", x + width - pad, line_y, text_height, *option.m_toggle ? color { 80, 255, 120, 255 } : tint, text_align::right);
    }

    // footer: scroll hint when the list is longer than the window
    float footer = row * 0.7f;
    painter.rect(x, rows_top + row * visible, width, footer, { 0, 0, 0, 230 });

    if (count > visible)
    {
        bool more_below = page->m_scroll + visible < count;
        color hint_tint = { 200, 200, 200, 255 };

        float hint_height = footer * 0.7f;
        float text_y = rows_top + row * visible + (footer - hint_height) * 0.5f;
        float arrow_height = hint_height * 0.5f;
        float arrow_width = arrow_height * 1.3f / painter.m_aspect;
        float gap = hint_height * 0.4f / painter.m_aspect;
        float total = arrow_width + gap + painter.text_width("More", hint_height);
        float start = x + width * 0.5f - total * 0.5f;

        painter.arrow(start + arrow_width * 0.5f, text_y + (hint_height - arrow_height) * 0.5f, arrow_height, hint_tint, !more_below);
        painter.text("More", start + arrow_width + gap, text_y, hint_height, hint_tint);
    }

    render_description(page->m_options[page->m_selected], x, rows_top + row * visible + footer + pad, width);
}

// wraps text on word boundaries into lines that fit the given width
static int wrap_text(draw& painter, const char* text, float height, float max_width, char lines[][96], int max_lines)
{
    int count = 0;
    char line[96] = {};
    int length = 0;

    const char* cursor = text;
    while (*cursor && count < max_lines)
    {
        const char* word_end = cursor;
        while (*word_end && *word_end != ' ')
            ++word_end;

        int word_length = static_cast<int>(word_end - cursor);
        char candidate[96] = {};
        snprintf(candidate, sizeof(candidate), "%s%s%.*s", line, length > 0 ? " " : "", word_length, cursor);

        if (length > 0 && painter.text_width(candidate, height) > max_width)
        {
            snprintf(lines[count++], 96, "%s", line);
            length = 0;
            line[0] = 0;
            continue;
        }

        snprintf(line, sizeof(line), "%s", candidate);
        length = static_cast<int>(strlen(line));

        cursor = *word_end == ' ' ? word_end + 1 : word_end;
    }

    if (length > 0 && count < max_lines)
        snprintf(lines[count++], 96, "%s", line);

    return count;
}

// the box under the menu: the selected option's description, or the spawner status while a vehicle is on its way
void menu::render_description(const menu_option& option, float x, float y, float width)
{
    draw& painter = draw::get();

    bool busy = spawner::get().busy() || weapon::get().busy() || teleport::get().busy();
    const char* text = option.m_description;

    if (spawner::get().busy())
        text = "Spawning, please wait";
    else if (weapon::get().busy())
        text = "Giving weapon, please wait";
    else if (teleport::get().busy())
        text = "Teleporting, please wait";

    if (!text || !*text)
        return;

    float pad = 0.006f;
    float line_height = 0.0238f;
    float text_height = line_height * 0.85f;
    color tint = busy ? color { 255, 200, 60, 255 } : color { 220, 220, 220, 255 };

    char lines[3][96] = {};
    int count = wrap_text(painter, text, text_height, width - pad * 2.0f, lines, 3);

    painter.rect(x, y, width, line_height * count + pad * 2.0f, { 0, 0, 0, 200 });

    for (int index = 0; index < count; ++index)
        painter.text(lines[index], x + pad, y + pad + line_height * index, text_height, tint);
}

void menu::render_keyboard()
{
    draw& painter = draw::get();

    float x = 0.26f;
    float y = 0.08f;
    float width = 0.26f;
    float banner = 0.07f;
    float row = 0.034f;
    float pad = 0.006f;
    float text_height = row * 0.7f;

    color red = { 200, 20, 30, 240 };
    color white = { 255, 255, 255, 255 };
    color dim = { 230, 230, 230, 255 };

    painter.rect(x, y, width, banner, red);
    painter.text(m_typing_title ? m_typing_title : "TEXT", x + width * 0.5f, y + (banner - banner * 0.55f) * 0.5f, banner * 0.55f, white, text_align::center);

    // the typed text with a cursor mark
    char field[32];
    snprintf(field, sizeof(field), "%s_", m_typed);

    float field_top = y + banner;
    painter.rect(x, field_top, width, row, { 0, 0, 0, 230 });
    painter.text(field, x + pad, field_top + (row - text_height) * 0.5f, text_height, white);

    float keys_top = field_top + row;
    float key_width = width / KEYBOARD_COLUMNS;
    float key_gap = 0.0015f;

    painter.rect(x, keys_top, width, row * (KEYBOARD_ROWS + 1), { 0, 0, 0, 170 });

    for (int key_row = 0; key_row < KEYBOARD_ROWS; ++key_row)
    {
        const char* characters = g_keyboard_rows[key_row];
        float key_top = keys_top + row * key_row;

        for (int column = 0; characters[column]; ++column)
        {
            bool selected = key_row == m_key_row && column == m_key_column;
            float key_left = x + key_width * column;

            if (selected)
                painter.rect(key_left + key_gap, key_top + key_gap, key_width - key_gap * 2.0f, row - key_gap * 2.0f, red);

            char label[2] = { characters[column], 0 };
            painter.text(label, key_left + key_width * 0.5f, key_top + (row - text_height) * 0.5f, text_height, selected ? white : dim, text_align::center);
        }
    }

    float action_top = keys_top + row * KEYBOARD_ROWS;
    float action_width = width / KEYBOARD_ACTIONS;

    for (int action = 0; action < KEYBOARD_ACTIONS; ++action)
    {
        bool selected = m_key_row == KEYBOARD_ROWS && action == m_key_column;
        float action_left = x + action_width * action;

        if (selected)
            painter.rect(action_left + key_gap, action_top + key_gap, action_width - key_gap * 2.0f, row - key_gap * 2.0f, red);

        painter.text(g_keyboard_actions[action], action_left + action_width * 0.5f, action_top + (row - text_height) * 0.5f, text_height, selected ? white : dim, text_align::center);
    }

    float footer = row * 0.7f;
    float footer_top = action_top + row;
    float hint_height = footer * 0.7f;

    painter.rect(x, footer_top, width, footer, { 0, 0, 0, 230 });
    painter.text("A types, B deletes, X or DONE spawns", x + width * 0.5f, footer_top + (footer - hint_height) * 0.5f, hint_height, { 200, 200, 200, 255 }, text_align::center);
}