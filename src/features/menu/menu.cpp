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
#include "utils/console/console.hpp"
#include "utils/controls/controls.hpp"
#include "utils/draw/draw.hpp"
#include "utils/gamepad/gamepad.hpp"
#include "utils/natives/natives.hpp"

#define VISIBLE_ROWS 10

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

static void config_flag_on()
{
    player::get().config_flag_on();
}

static void config_flag_off()
{
    player::get().config_flag_off();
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
static void weapon_give() { weapon::get().give_selected(); }
static void weapon_equip() { weapon::get().equip_selected(); }
static void weapon_give_all() { weapon::get().give_all(); }
static void weapon_remove_all() { weapon::get().remove_all_weapons(); }

static void spawn_last_vehicle() { spawner::get().spawn_last_vehicle(); }
static void spawn_nearby_vehicle() { spawner::get().spawn_nearby_vehicle(); }
static void spawn_clone() { spawner::get().clone_player(); }
static void spawn_bodyguard() { spawner::get().spawn_bodyguard(); }
static void spawn_delete() { spawner::get().delete_spawned(); }
static void wardrobe_apply() { spawner::get().apply_outfit(); }

static void set_time_morning()
{
    natives::get().call_void(native_id::set_clock_time, 8, 0, 0, false);
}

static void set_time_noon()
{
    natives::get().call_void(native_id::set_clock_time, 12, 0, 0, false);
}

static void set_time_night()
{
    natives::get().call_void(native_id::set_clock_time, 23, 0, 0, false);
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
        { "Never wanted", nullptr, &features.m_never_wanted },
        { "Police ignore player", nullptr, &features.m_police_ignore },
        { "Everyone ignores player", nullptr, &features.m_everyone_ignore },
        { "Wanted level", nullptr, nullptr, nullptr, &features.m_wanted_level, 0, 5 },
        { "Apply wanted level", &set_wanted_level },
        { "Lock wanted level", nullptr, &features.m_lock_wanted },
        { "Max wanted (5 stars)", &max_wanted_level },
        { "Clear wanted level", &clear_wanted_level },
        { "Clear all suspects", &clear_suspects },
    };

    m_player_movement.m_title = "MOVEMENT";
    m_player_movement.m_options =
    {
        { "Noclip (fly)", nullptr, &features.m_noclip },
        { "Noclip speed", nullptr, nullptr, nullptr, &features.m_noclip_speed, 1, 10 },
        { "Run speed", nullptr, nullptr, nullptr, &features.m_run_speed, 1, 5 },
        { "Swim speed", nullptr, nullptr, nullptr, &features.m_swim_speed, 1, 5 },
        { "Super jump", nullptr, &features.m_super_jump },
        { "Unlimited stamina", nullptr, &features.m_unlimited_stamina },
        { "Unlimited breath underwater", nullptr, &features.m_unlimited_breath },
        { "No gravity", nullptr, &features.m_no_gravity },
        { "No collision", nullptr, &features.m_no_collision },
        { "Ragdoll", nullptr, &features.m_ragdoll },
        { "Drunk", nullptr, &features.m_drunk },
        { "Clear tasks", &clear_player_tasks },
    };

    m_player_proofs.m_title = "PROOFS";
    m_player_proofs.m_options =
    {
        { "Bullet proof", nullptr, &features.m_proof_bullet },
        { "Fire proof", nullptr, &features.m_proof_fire },
        { "Explosion proof", nullptr, &features.m_proof_explosion },
        { "Collision proof", nullptr, &features.m_proof_collision },
        { "Melee proof", nullptr, &features.m_proof_melee },
        { "Drown proof", nullptr, &features.m_proof_drown },
    };

    m_player_appearance.m_title = "MODEL CHANGER";
    m_player_appearance.m_options =
    {
        { "Use nearest ped model", &model_nearest_ped },
        { "Use aimed ped model", &model_aimed_ped },
        { "Restore original model", &model_restore },
        { "Invisible", nullptr, &features.m_invisible },
        { "Opacity", nullptr, nullptr, nullptr, &features.m_opacity, 1, 10 },
    };

    m_player_flags.m_title = "CONFIG FLAGS";
    m_player_flags.m_options =
    {
        { "Flag id", nullptr, nullptr, nullptr, &features.m_config_flag, 0, 511 },
        { "Set flag on", &config_flag_on },
        { "Set flag off", &config_flag_off },
    };

    m_player_wardrobe.m_title = "WARDROBE";
    m_player_wardrobe.m_options =
    {
        { "Outfit", nullptr, nullptr, nullptr, &spawner::get().m_outfit_index, 0, creation::max_outfits - 1, &spawner::describe_outfit },
        { "Apply outfit", &wardrobe_apply },
    };

    m_player_spawner.m_title = "SPAWNER";
    m_player_spawner.m_options =
    {
        { "Clone player", &spawn_clone },
        { "Spawn bodyguard", &spawn_bodyguard },
        { "Bodyguards invincible", nullptr, &spawner::get().m_bodyguard_invincible },
        { "Delete spawned peds", &spawn_delete },
    };

    m_player.m_title = "PLAYER";
    m_player.m_options =
    {
        { "God mode", nullptr, &features.m_god_mode },
        { "Auto heal", nullptr, &features.m_auto_heal },
        { "Fast health regen", nullptr, &features.m_fast_regen },
        { "Unlimited special ability", nullptr, &features.m_unlimited_special },
        { "Forcefield", nullptr, &features.m_forcefield },
        { "Show player info", nullptr, &features.m_show_info },
        { "Wanted", nullptr, nullptr, &m_player_wanted },
        { "Movement", nullptr, nullptr, &m_player_movement },
        { "Proofs", nullptr, nullptr, &m_player_proofs },
        { "Model changer", nullptr, nullptr, &m_player_appearance },
        { "Config flags", nullptr, nullptr, &m_player_flags },
        { "Wardrobe", nullptr, nullptr, &m_player_wardrobe },
        { "Spawner", nullptr, nullptr, &m_player_spawner },
        { "Heal", &heal_player },
        { "Fill special ability", &fill_special_ability },
        { "Push everything away", &push_everything },
        { "Clean", &clean_player },
        { "Suicide", &suicide_player },
    };

    vehicle& cars = vehicle::get();

    m_vehicle_doors.m_title = "DOORS";
    m_vehicle_doors.m_options =
    {
        { "Open all doors", &vehicle_open_doors },
        { "Close all doors", &vehicle_close_doors },
        { "Lock doors", &vehicle_lock_doors },
        { "Unlock doors", &vehicle_unlock_doors },
        { "Roll windows down", &vehicle_windows_down },
    };

    m_vehicle_lights.m_title = "LIGHTS";
    m_vehicle_lights.m_options =
    {
        { "Lights on", nullptr, &cars.m_lights_on },
        { "Full beam", nullptr, &cars.m_fullbeam },
        { "Interior light", nullptr, &cars.m_interior_light },
        { "Hazard indicators", nullptr, &cars.m_indicators },
        { "Alarm", nullptr, &cars.m_alarm },
    };

    m_vehicle_performance.m_title = "PERFORMANCE";
    m_vehicle_performance.m_options =
    {
        { "Power multiplier", nullptr, nullptr, nullptr, &cars.m_power, 1, 20 },
        { "Top speed bonus (x10 %)", nullptr, nullptr, nullptr, &cars.m_top_speed, -5, 50 },
        { "Speed limit (x20 km/h)", nullptr, nullptr, nullptr, &cars.m_max_speed, 0, 20 },
        { "Boost forward", &vehicle_boost },
        { "Stop instantly", &vehicle_stop },
        { "Handbrake", nullptr, &cars.m_handbrake },
        { "Burnout", nullptr, &cars.m_burnout },
        { "No gravity", nullptr, &cars.m_no_gravity },
    };

    m_vehicle.m_title = "VEHICLE";
    m_vehicle.m_options =
    {
        { "God mode", nullptr, &cars.m_god_mode },
        { "Auto repair", nullptr, &cars.m_auto_repair },
        { "Engine always on", nullptr, &cars.m_engine_always_on },
        { "Marked as stolen", nullptr, &cars.m_stolen },
        { "Dirt level", nullptr, nullptr, nullptr, &cars.m_dirt, 0, 10 },
        { "Performance", nullptr, nullptr, &m_vehicle_performance },
        { "Doors", nullptr, nullptr, &m_vehicle_doors },
        { "Lights", nullptr, nullptr, &m_vehicle_lights },
        { "Repair", &vehicle_repair },
        { "Clean", &vehicle_clean },
        { "Flip upright", &vehicle_flip },
        { "Burst tyres", &vehicle_burst_tyres },
        { "Fix tyres", &vehicle_fix_tyres },
        { "Enter nearest vehicle", &vehicle_enter_nearest },
        { "Explode", &vehicle_explode },
        { "Delete", &vehicle_remove },
        { "Spawner", nullptr, nullptr, &m_vehicle_spawner },
    };

    weapon& guns = weapon::get();

    m_weapon_list.m_title = "WEAPONS";
    m_weapon_list.m_options =
    {
        { "Weapon", nullptr, nullptr, nullptr, &guns.m_selected, 0, g_weapon_count - 1, &weapon::describe_weapon },
        { "Give", &weapon_give },
        { "Equip", &weapon_equip },
        { "Give all weapons", &weapon_give_all },
        { "Remove all weapons", &weapon_remove_all },
    };

    m_vehicle_spawner.m_title = "SPAWNER";
    m_vehicle_spawner.m_options =
    {
        { "Spawn my last vehicle again", &spawn_last_vehicle },
        { "Nearby model", nullptr, nullptr, nullptr, &spawner::get().m_nearby_index, 0, spawner::max_nearby - 1, &spawner::describe_nearby },
        { "Spawn selected nearby model", &spawn_nearby_vehicle },
    };

    m_weapon.m_title = "WEAPON";
    m_weapon.m_options =
    {
        { "Infinite clip (no reload)", nullptr, &guns.m_infinite_clip },
        { "Infinite ammo", nullptr, &guns.m_infinite_ammo },
        { "Explosive ammo", nullptr, &guns.m_explosive_ammo },
        { "Explosion type", nullptr, nullptr, nullptr, &guns.m_explosion_type, 0, 80 },
        { "Fire ammo", nullptr, &guns.m_fire_ammo },
        { "Damage multiplier (experimental)", nullptr, &guns.m_damage_modifier },
        { "Damage x", nullptr, nullptr, nullptr, &guns.m_damage_multiplier, 1, 100 },
        { "Fire blanks", nullptr, &guns.m_fire_blanks },
        { "Refill current weapon", &weapon_refill },
        { "Drop current weapon", &weapon_drop },
        { "Holster weapon", &weapon_holster },
        { "Remove all ammo", &weapon_remove_ammo },
        { "Weapons", nullptr, nullptr, &m_weapon_list },
    };

    m_world.m_title = "WORLD";
    m_world.m_options =
    {
        { "Time: morning", &set_time_morning },
        { "Time: noon", &set_time_noon },
        { "Time: night", &set_time_night },
    };

    m_settings.m_title = "SETTINGS";
    m_settings.m_options =
    {
        { "Trace native calls", nullptr, &natives::get().m_trace },
        { "Unload menu", &request_unload },
    };

    m_root.m_title = "HOME";
    m_root.m_options =
    {
        { "Player", nullptr, nullptr, &m_player },
        { "Vehicle", nullptr, nullptr, &m_vehicle },
        { "Weapon", nullptr, nullptr, &m_weapon },
        { "World", nullptr, nullptr, &m_world },
        { "Settings", nullptr, nullptr, &m_settings },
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
    draw::get().clear_status_text();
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
            m_restored = true;
        }

        return;
    }

    handle_input();
    player::get().tick();
    vehicle::get().tick();
    weapon::get().tick();
    spawner::get().tick();

    if (m_open)
    {
        controls::get().block_menu_actions();

        if (controls::get().m_probe)
            controls::get().probe();

        render();
    }

    player::get().draw_info();
}

void menu::handle_input()
{
    gamepad& pad = gamepad::get();
    pad.update();

    // right bumper plus the a face button on the controller, VK_F4 on the keyboard
    bool toggle = key_pressed(VK_F4) || (pad.down(XINPUT_GAMEPAD_RIGHT_SHOULDER) && pad.pressed(XINPUT_GAMEPAD_A));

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

    const char* hint = count > visible ? (page->m_scroll + visible < count ? "v more" : "^ more") : "";
    painter.text(hint, x + width * 0.5f, rows_top + row * visible + (footer - footer * 0.7f) * 0.5f, footer * 0.7f, { 200, 200, 200, 255 }, text_align::center);
}