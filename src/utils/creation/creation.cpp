#include <windows.h>
#include <cstdio>
#include <cstring>

#include "creation.hpp"
#include "utils/console/console.hpp"
#include "utils/hooking/hooking.hpp"

#define LEARNED_FILE L"uhm-menu-learned.ini"
// cell holding the cancellation token of each creator, a pointer into the script heap of the session it was captured in
static const int32_t g_cancel_cell[static_cast<int>(creation_kind::count)] = { 12, 12, 11, 8, 3 };

static const char* kind_name(creation_kind kind)
{
    switch (kind)
    {
    case creation_kind::vehicle: return "vehicle";
    case creation_kind::ped: return "ped";
    case creation_kind::ped_from_model: return "ped_from_model";
    case creation_kind::give_item: return "give_item";
    case creation_kind::outfit: return "outfit";
    default: return "unknown";
    }
}

creation& creation::get()
{
    static creation instance;
    return instance;
}

template<int index>
void creation::detour(native_context* context)
{
    creation& self = creation::get();
    hook_entry& entry = self.m_hooks[index];

    if (entry.m_original)
        entry.m_original(context);

    if (context && context->m_arg_count >= 0)
        self.on_call(static_cast<creation_kind>(index), context);
}

bool creation::init()
{
    const native_id ids[static_cast<int>(creation_kind::count)] =
    {
        native_id::vi_create_vehicle_async,
        native_id::vi_create_ped_async,
        native_id::vi_create_ped_from_model_async,
        native_id::vi_give_item_to_ped_async,
        native_id::vi_request_ped_outfit_async,
    };

    void (*detours[static_cast<int>(creation_kind::count)])(native_context*) =
    {
        &creation::detour<0>, &creation::detour<1>, &creation::detour<2>, &creation::detour<3>, &creation::detour<4>,
    };

    build_path();
    load();

    int hooked = 0;

    for (int index = 0; index < static_cast<int>(creation_kind::count); ++index)
    {
        hook_entry& entry = m_hooks[index];
        entry.m_id = ids[index];
        entry.m_target = natives::get().find(entry.m_id);

        if (!entry.m_target)
            continue;

        void* original = nullptr;
        if (!hooking::get().create(entry.m_target, detours[index], &original))
        {
            entry.m_target = nullptr;
            continue;
        }

        entry.m_original = reinterpret_cast<native_handler>(original);
        hooked++;
    }

    console::get().field("creation hooks", "%d of %d", hooked, static_cast<int>(creation_kind::count));

    return true;
}

void creation::shutdown()
{
    if (m_dirty)
        save();

    for (int index = 0; index < static_cast<int>(creation_kind::count); ++index)
    {
        if (m_hooks[index].m_target && m_hooks[index].m_original)
            hooking::get().remove(m_hooks[index].m_target);

        m_hooks[index].m_original = nullptr;
    }
}

bool creation::learned(creation_kind kind) const
{
    return m_calls[static_cast<int>(kind)].m_seen;
}

const captured_call& creation::call(creation_kind kind) const
{
    return m_calls[static_cast<int>(kind)];
}

void* creation::replay(creation_kind kind, uint64_t* args, int32_t argc)
{
    int index = static_cast<int>(kind);
    int32_t cancel_cell = g_cancel_cell[index];

    if (!args || argc <= cancel_cell)
        return nullptr;

    hook_entry& entry = m_hooks[index];

    native_handler handler = entry.m_original ? entry.m_original : natives::get().find(entry.m_id);
    if (!handler)
        return nullptr;

    // the engine dereferences the token, so the stale pointer becomes none; the ped creators carry a list pointer just before it
    args[cancel_cell] = 0;

    if (kind == creation_kind::ped || kind == creation_kind::ped_from_model)
        args[cancel_cell - 1] = 0;

    uint64_t result[2] = {};
    native_context context {};
    context.m_args = args;
    context.m_result = result;
    context.m_arg_count = argc;
    context.m_result_count = 1;
    handler(&context);

    uint8_t* task = reinterpret_cast<uint8_t*>(result[0]);
    if (!task)
    {
        console::get().log(log_level::warn, "the game returned no task for the %s request", kind_name(kind));
        return nullptr;
    }

    uint8_t state = task[task_state_offset];

    if (state >= task_state_final)
    {
        console::get().log(log_level::warn, "the game refused the %s request (task state %u)", kind_name(kind), state);
        return nullptr;
    }

    return task;
}

uint32_t creation::outfit(int32_t index) const
{
    if (index < 0 || index >= m_outfit_count)
        return 0;

    return m_outfits[index];
}

void creation::on_call(creation_kind kind, native_context* context)
{
    captured_call& target = m_calls[static_cast<int>(kind)];

    int32_t count = context->m_arg_count < 16 ? context->m_arg_count : 16;

    // only the player's own outfit requests are useful, the token and trailing cells are the same for every ped
    if (kind == creation_kind::outfit)
    {
        if (count >= 3 && m_player.valid() && context->m_args[0] == m_player.m_low && context->m_args[1] == m_player.m_high)
            remember_outfit(static_cast<uint32_t>(context->m_args[2]));
    }

    bool first = !target.m_seen;

    target.m_seen = true;
    target.m_argc = count;
    memcpy(target.m_args, context->m_args, sizeof(uint64_t) * count);

    if (first)
    {
        m_dirty = true;
        save();
    }
}

void creation::remember_outfit(uint32_t outfit)
{
    if (outfit == 0)
        return;

    for (int32_t index = 0; index < m_outfit_count; ++index)
    {
        if (m_outfits[index] == outfit)
            return;
    }

    if (m_outfit_count >= max_outfits)
    {
        memmove(m_outfits, m_outfits + 1, sizeof(uint32_t) * (max_outfits - 1));
        m_outfit_count = max_outfits - 1;
    }

    m_outfits[m_outfit_count++] = outfit;
    m_dirty = true;
    save();
}

void creation::build_path()
{
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&kind_name), &module);

    DWORD length = GetModuleFileNameW(module, m_path, 260);
    if (!length)
    {
        m_path[0] = 0;
        return;
    }

    for (DWORD i = length; i > 0; i--)
    {
        if (m_path[i - 1] != L'\\')
            continue;

        m_path[i] = 0;
        wcscat_s(m_path, LEARNED_FILE);
        return;
    }

    m_path[0] = 0;
}

void creation::load()
{
    if (!m_path[0])
        return;

    FILE* file = nullptr;
    if (_wfopen_s(&file, m_path, L"rb") != 0 || !file)
        return;

    char line[1024];

    while (fgets(line, sizeof(line), file))
    {
        char* equals = strchr(line, '=');
        if (!equals)
            continue;

        *equals = 0;
        char* values = equals + 1;

        if (strcmp(line, "outfits") == 0)
        {
            m_outfit_count = 0;

            for (char* token = strtok(values, ", \r\n"); token && m_outfit_count < max_outfits; token = strtok(nullptr, ", \r\n"))
                m_outfits[m_outfit_count++] = static_cast<uint32_t>(strtoull(token, nullptr, 16));

            continue;
        }

        for (int index = 0; index < static_cast<int>(creation_kind::count); ++index)
        {
            if (strcmp(line, kind_name(static_cast<creation_kind>(index))) != 0)
                continue;

            captured_call& target = m_calls[index];
            target.m_argc = 0;

            for (char* token = strtok(values, ", \r\n"); token && target.m_argc < 16; token = strtok(nullptr, ", \r\n"))
                target.m_args[target.m_argc++] = strtoull(token, nullptr, 16);

            target.m_seen = target.m_argc > 0;
        }
    }

    fclose(file);
}

void creation::save()
{
    if (!m_path[0])
        return;

    FILE* file = nullptr;
    if (_wfopen_s(&file, m_path, L"wb") != 0 || !file)
        return;

    for (int index = 0; index < static_cast<int>(creation_kind::count); ++index)
    {
        const captured_call& target = m_calls[index];
        if (!target.m_seen)
            continue;

        fprintf(file, "%s=", kind_name(static_cast<creation_kind>(index)));

        for (int32_t cell = 0; cell < target.m_argc; ++cell)
            fprintf(file, "%s%llX", cell ? "," : "", target.m_args[cell]);

        fprintf(file, "\n");
    }

    if (m_outfit_count > 0)
    {
        fprintf(file, "outfits=");

        for (int32_t index = 0; index < m_outfit_count; ++index)
            fprintf(file, "%s%X", index ? "," : "", m_outfits[index]);

        fprintf(file, "\n");
    }

    fclose(file);
    m_dirty = false;
}