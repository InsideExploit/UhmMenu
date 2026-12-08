#include <Windows.h>

#include <atomic>

#include "features/menu/menu.hpp"
#include "features/player/player.hpp"
#include "features/vehicle/vehicle.hpp"
#include "features/weapon/weapon.hpp"
#include "utils/console/console.hpp"
#include "utils/controls/controls.hpp"
#include "utils/creation/creation.hpp"
#include "features/spawner/spawner.hpp"
#include "features/teleport/teleport.hpp"
#include "features/world/world.hpp"
#include "utils/draw/draw.hpp"
#include "utils/font/font.hpp"
#include "utils/game/game.hpp"
#include "utils/gamepad/gamepad.hpp"
#include "utils/hooking/hooking.hpp"
#include "utils/natives/natives.hpp"
#include "utils/script_hook/script_hook.hpp"
#include "utils/texture/texture.hpp"

static std::atomic<bool> g_unload = false;
static wchar_t g_log_path[MAX_PATH] {};

static void on_tick()
{
    menu::get().tick();

    if (menu::get().m_unload_requested)
        g_unload = true;
}

static void build_log_path(HMODULE module)
{
    DWORD length = GetModuleFileNameW(module, g_log_path, MAX_PATH);
    if (!length)
        return;

    for (DWORD i = length; i > 0; i--)
    {
        if (g_log_path[i - 1] != L'\\')
            continue;

        g_log_path[i] = 0;
        wcscat_s(g_log_path, L"uhm-menu.log");
        return;
    }
}

static void log_process()
{
    char process[MAX_PATH] {};
    GetModuleFileNameA(nullptr, process, MAX_PATH);

    console::get().log(log_level::info, "dll loaded");
    console::get().field("process", "%s", process);
    console::get().field("pid", "%u", GetCurrentProcessId());
    console::get().field("log file", "%ls", g_log_path);
}

static bool wait_for_title()
{
    if (game::get().init())
    {
        console::get().log(log_level::ok, "title image already mapped, runtime injection");
        return true;
    }

    console::get().log(log_level::info, "title image not mapped yet, waiting for larp to map it");

    for (int attempt = 0; attempt < 2400 && !g_unload; attempt++)
    {
        if (game::get().init())
            return true;

        if (attempt % 40 == 39)
            console::get().log(log_level::info, "still waiting for the title image (%d s)", (attempt + 1) / 4);

        Sleep(250);
    }

    return false;
}

static bool init(HMODULE module)
{
    build_log_path(module);

    if (!console::get().init(L"UhmMenu", g_log_path))
        console::get().log(log_level::warn, "console setup incomplete, colors may be missing");

    console::get().banner();
    log_process();

    if (!wait_for_title())
    {
        console::get().log(log_level::error, "title image not found, is this the xbox 1.0.2.1 build under larp?");
        return false;
    }

    game& title = game::get();
    console::get().log(log_level::ok, "title image found");
    console::get().field("base", "0x%llX", title.m_base);
    console::get().field("size", "0x%X", title.m_size);
    console::get().field("timestamp", "0x%08X", title.m_timestamp);
    console::get().field(".text", "0x%llX-0x%llX", title.m_text_start, title.m_text_end);
    console::get().field("pdata entries", "%u", title.m_exception_count);

    console::get().log(log_level::info, "scanning native handlers");

    DWORD started = GetTickCount();

    if (!natives::get().init())
    {
        console::get().log(log_level::error, "native handler scan failed, only %zu handlers found", natives::get().m_handler_count);
        return false;
    }

    console::get().log(log_level::ok, "native handlers scanned in %u ms", GetTickCount() - started);
    console::get().field("handlers", "%zu", natives::get().m_handler_count);
    console::get().field("PLAYER_PED_ID", "0x%llX", reinterpret_cast<uintptr_t>(natives::get().find(native_id::player_ped_id)));
    console::get().field("GET_FRAME_COUNT", "0x%llX", reinterpret_cast<uintptr_t>(natives::get().find(native_id::get_frame_count)));

    if (!hooking::get().init())
    {
        console::get().log(log_level::error, "minhook failed to initialize");
        return false;
    }

    console::get().log(log_level::ok, "minhook ready");

    if (!draw::get().init())
        return false;

    if (!texture::get().init())
        return false;

    if (!font::get().init())
        return false;

    if (!controls::get().init())
        return false;

    if (!gamepad::get().init())
        return false;

    if (!player::get().init())
        return false;

    if (!vehicle::get().init())
        return false;

    if (!weapon::get().init())
        return false;

    if (!spawner::get().init())
        return false;

    if (!world::get().init())
        return false;

    if (!teleport::get().init())
        return false;

    if (!creation::get().init())
        return false;

    if (!menu::get().init())
        return false;

    script_hook::get().m_on_tick = &on_tick;

    if (!script_hook::get().init())
    {
        console::get().log(log_level::error, "could not hook the script tick");
        return false;
    }

    console::get().log(log_level::ok, "script tick hooked on PLAYER_PED_ID");
    console::get().log(log_level::info, "F4 or RB + A opens the menu, arrows or d-pad move, enter or A selects, backspace or B goes back, END unloads");

    return true;
}

static void shutdown()
{
    console::get().log(log_level::info, "unloading");

    script_hook::get().shutdown();
    creation::get().shutdown();
    menu::get().shutdown();
    spawner::get().shutdown();
    weapon::get().shutdown();
    vehicle::get().shutdown();
    player::get().shutdown();
    gamepad::get().shutdown();
    controls::get().shutdown();
    font::get().shutdown();
    texture::get().shutdown();
    draw::get().shutdown();
    hooking::get().shutdown();
    natives::get().shutdown();
    game::get().shutdown();

    console::get().log(log_level::info, "unloaded");
    console::get().shutdown();
}

static DWORD WINAPI main_thread(LPVOID param)
{
    HMODULE module = static_cast<HMODULE>(param);

    if (init(module))
    {
        bool first_tick_logged = false;
        DWORD hooked_at = GetTickCount();
        DWORD last_warning = hooked_at;
        DWORD end_pressed_at = 0;

        while (!g_unload)
        {
            // the unload goes through the script tick first so the player state is restored
            if (GetAsyncKeyState(VK_END) & 0x8000)
            {
                menu::get().m_unload_requested = true;
                end_pressed_at = end_pressed_at ? end_pressed_at : GetTickCount();
            }

            if (end_pressed_at && GetTickCount() - end_pressed_at > 1000)
                g_unload = true;

            uint32_t ticks = script_hook::get().m_tick_count;

            if (!first_tick_logged && ticks > 0)
            {
                console::get().log(log_level::ok, "first script tick received, the invoker is live");
                console::get().field("script thread", "%u", script_hook::get().m_tick_thread.load());
                first_tick_logged = true;
            }

            // scripts only call PLAYER_PED_ID during gameplay, so a long silence usually means a menu or loading screen
            if (!first_tick_logged && GetTickCount() - last_warning > 10000)
            {
                console::get().log(log_level::warn, "no script tick yet after %u s, the game must be in gameplay", (GetTickCount() - hooked_at) / 1000);
                last_warning = GetTickCount();
            }

            Sleep(50);
        }
    }
    else
    {
        console::get().log(log_level::error, "initialization failed, unloading in 5 s");
        Sleep(5000);
    }

    shutdown();

    FreeLibraryAndExitThread(module, 0);
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved)
{
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;

    HANDLE thread = CreateThread(nullptr, 0, main_thread, module, 0, nullptr);
    if (!thread)
        return FALSE;

    CloseHandle(thread);

    return TRUE;
}