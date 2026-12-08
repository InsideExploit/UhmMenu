#pragma once

#include <cstdint>
#include <vector>

struct submenu;

struct menu_option
{
    const char* m_label = nullptr;
    void (*m_on_select)() = nullptr;
    bool* m_toggle = nullptr;
    submenu* m_child = nullptr;
    int32_t* m_value = nullptr;
    int32_t m_min = 0;
    int32_t m_max = 0;
    const char* (*m_describe)(int32_t) = nullptr;
};

struct submenu
{
    const char* m_title = nullptr;
    std::vector<menu_option> m_options;
    int m_selected = 0;
    int m_scroll = 0;
};

class menu
{
public:
    static menu& get();

    bool init();
    void shutdown();

    void tick();
    void open();
    void close();

    bool m_open = false;
    bool m_unload_requested = false;

private:
    menu() = default;

    menu(const menu&) = delete;
    menu& operator=(const menu&) = delete;

    void build();
    void handle_input();
    void render();

    bool key_pressed(int key);
    submenu* current();

    submenu m_root;
    submenu m_player;
    submenu m_player_wanted;
    submenu m_player_movement;
    submenu m_player_proofs;
    submenu m_player_flags;
    submenu m_player_appearance;
    submenu m_player_wardrobe;
    submenu m_player_spawner;
    submenu m_vehicle;
    submenu m_vehicle_doors;
    submenu m_vehicle_lights;
    submenu m_vehicle_performance;
    submenu m_weapon;
    submenu m_weapon_list;
    submenu m_vehicle_spawner;
    submenu m_world;
    submenu m_settings;

    std::vector<submenu*> m_stack;
    bool m_key_state[256] {};
    bool m_restored = false;
};