#include <Windows.h>

#include "script_hook.hpp"
#include "utils/hooking/hooking.hpp"
#include "utils/console/console.hpp"

script_hook& script_hook::get()
{
    static script_hook instance;
    return instance;
}

bool script_hook::init()
{
    natives& invoker = natives::get();

    m_target = invoker.find(native_id::player_ped_id);
    if (!m_target)
        return false;

    if (!invoker.find(native_id::get_frame_count))
        return false;

    console::get().field("hook target", "0x%llX", reinterpret_cast<uintptr_t>(m_target));

    void* original = nullptr;
    if (!hooking::get().create(m_target, &script_hook::hooked_player_ped_id, &original))
    {
        console::get().log(log_level::error, "minhook could not place the detour on PLAYER_PED_ID");
        return false;
    }

    m_original = reinterpret_cast<native_handler>(original);
    m_hooked = true;

    return true;
}

void script_hook::shutdown()
{
    m_stopping = true;

    if (!m_hooked)
        return;

    // give the current tick a moment to finish and let the next one notice the stop flag
    for (int i = 0; i < 20 && m_in_tick; i++)
        Sleep(10);

    hooking::get().remove(m_target);
    m_hooked = false;

    Sleep(100);
}

// PLAYER_PED_ID is called by many scripts every frame on the script thread, so the
// first call of each new frame is a safe place to run our own code inside the game
void script_hook::hooked_player_ped_id(native_context* context)
{
    script_hook& self = script_hook::get();

    if (self.m_original)
        self.m_original(context);

    if (!context || context->m_arg_count < 0)
        return;

    if (self.m_stopping || self.m_in_tick.exchange(true))
        return;

    self.tick();

    self.m_in_tick = false;
}

void script_hook::tick()
{
    natives& invoker = natives::get();

    invoker.m_callable = true;

    int32_t frame = invoker.call<int32_t>(native_id::get_frame_count);

    if (frame != m_last_frame)
    {
        m_last_frame = frame;
        m_tick_count++;
        m_tick_thread = GetCurrentThreadId();

        if (m_on_tick)
            m_on_tick();
    }

    invoker.m_callable = false;
}