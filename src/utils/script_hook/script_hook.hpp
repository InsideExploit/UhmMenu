#pragma once

#include <atomic>
#include <cstdint>

#include "utils/natives/natives.hpp"

class script_hook
{
public:
    using tick_callback = void (*)();

    static script_hook& get();

    bool init();
    void shutdown();

    tick_callback m_on_tick = nullptr;

    std::atomic<bool> m_stopping = false;
    std::atomic<uint32_t> m_tick_count = 0;
    std::atomic<uint32_t> m_tick_thread = 0;

private:
    script_hook() = default;

    script_hook(const script_hook&) = delete;
    script_hook& operator=(const script_hook&) = delete;

    static void hooked_player_ped_id(native_context* context);
    void tick();

    native_handler m_target = nullptr;
    native_handler m_original = nullptr;

    std::atomic<bool> m_in_tick = false;
    int32_t m_last_frame = -1;
    bool m_hooked = false;
};