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
    uint64_t m_payload = 0;
    void (*m_on_payload)(uint64_t) = nullptr;
    const char* m_description = nullptr;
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

    // shows the on screen keyboard and hands the finished text to on_typed
    void begin_typing(const char* title, void (*on_typed)(const char*));

    bool m_open = false;
    bool m_combo_held = false;
    bool m_unload_requested = false;

private:
    menu() = default;

    menu(const menu&) = delete;
    menu& operator=(const menu&) = delete;

    void build();
    void handle_input();
    void handle_typing();
    void render();
    void render_description(const menu_option& option, float x, float y, float width);
    void render_keyboard();
    void type_character(char character);
    void finish_typing(bool accepted);

    bool key_pressed(int key);
    submenu* current();

    submenu m_root;
    submenu m_player;
    submenu m_player_wanted;
    submenu m_player_movement;
    submenu m_player_proofs;
    submenu m_player_appearance;
    submenu m_player_wardrobe;
    submenu m_vehicle;
    submenu m_vehicle_doors;
    submenu m_vehicle_lights;
    submenu m_vehicle_performance;
    submenu m_weapon;
    submenu m_weapon_categories;
    std::vector<submenu> m_weapon_category_pages;
    submenu m_vehicle_spawner;
    submenu m_vehicle_categories;
    std::vector<submenu> m_vehicle_category_pages;
    submenu m_teleport;
    submenu m_teleport_places;
    std::vector<submenu> m_teleport_place_pages;
    submenu m_world;
    submenu m_world_time;
    submenu m_world_weather;
    submenu m_world_weather_types;
    submenu m_world_population;
    submenu m_settings;

    std::vector<submenu*> m_stack;
    bool m_key_state[256] {};
    bool m_restored = false;

    // on screen keyboard state, driven by the d-pad or typed on a real keyboard
    bool m_typing = false;
    char m_typed[24] = {};
    int m_typed_length = 0;
    int m_key_row = 0;
    int m_key_column = 0;
    const char* m_typing_title = nullptr;
    void (*m_on_typed)(const char*) = nullptr;
};