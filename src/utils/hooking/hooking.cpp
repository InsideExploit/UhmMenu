#include <Windows.h>

#include <MinHook.h>

#include "hooking.hpp"

hooking& hooking::get()
{
    static hooking instance;
    return instance;
}

bool hooking::init()
{
    if (m_ready)
        return true;

    if (MH_Initialize() != MH_OK)
        return false;

    m_ready = true;

    return true;
}

void hooking::shutdown()
{
    if (!m_ready)
        return;

    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();

    m_ready = false;
}

bool hooking::create(void* target, void* detour, void** original)
{
    if (!m_ready || !target || !detour)
        return false;

    if (MH_CreateHook(target, detour, original) != MH_OK)
        return false;

    if (MH_EnableHook(target) != MH_OK)
    {
        MH_RemoveHook(target);
        return false;
    }

    return true;
}

bool hooking::remove(void* target)
{
    if (!m_ready || !target)
        return false;

    MH_DisableHook(target);

    return MH_RemoveHook(target) == MH_OK;
}