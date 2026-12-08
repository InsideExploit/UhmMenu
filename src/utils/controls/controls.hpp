#pragma once

#include <cstdint>
#include <vector>

struct control_action
{
    const char* m_name = nullptr;
    uint32_t m_hash = 0;
    bool m_blocked = false;
};

class controls
{
public:
    static controls& get();

    bool init();
    void shutdown();

    // disables the menu related actions for this frame; movement and camera stay enabled
    void block_menu_actions();

    // logs every action that was just pressed, used to map the names of this build
    void probe();

    bool m_probe = false;

private:
    controls() = default;

    controls(const controls&) = delete;
    controls& operator=(const controls&) = delete;

    void add(const char* name, bool blocked);

    std::vector<control_action> m_actions;
};