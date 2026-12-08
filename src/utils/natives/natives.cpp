#include <Windows.h>

#include "natives.hpp"
#include "utils/game/game.hpp"
#include "utils/console/console.hpp"

natives& natives::get()
{
    static natives instance;
    return instance;
}

bool natives::init()
{
    game& title = game::get();
    if (!title.m_exception_table)
        return false;

    m_handlers.clear();
    m_handlers.reserve(7000);

    auto table = reinterpret_cast<RUNTIME_FUNCTION*>(title.m_exception_table);
    size_t duplicates = 0;

    for (uint32_t i = 0; i < title.m_exception_count; i++)
    {
        uintptr_t start = title.rva_to_address(table[i].BeginAddress);
        uintptr_t end = title.rva_to_address(table[i].EndAddress);

        if (!start || !end || end <= start)
            continue;

        if (end - start < 0x10 || !title.contains_code(start, end - start))
            continue;

        uint64_t hash = 0;
        if (!scan_handler(start, end, hash))
            continue;

        auto found = m_handlers.find(hash);
        if (found != m_handlers.end())
        {
            duplicates++;
            found->second = nullptr;
            continue;
        }

        m_handlers[hash] = reinterpret_cast<native_handler>(start);
    }

    if (duplicates)
        console::get().log(log_level::warn, "%zu native ids were seen twice and are not bound", duplicates);

    m_handler_count = m_handlers.size() - duplicates;

    return m_handler_count > 6000;
}

void natives::shutdown()
{
    m_callable = false;
    m_handlers.clear();
    m_handler_count = 0;
}

// every handler starts with `cmp dword [rcx+10h], 0 / js cold` and the cold block
// does `mov rax, [args] / mov rcx, imm64 / mov [rax], rcx`, so the id is the imm64
bool natives::scan_handler(uintptr_t start, uintptr_t end, uint64_t& hash)
{
    size_t length = end - start;
    if (length > 0x50)
        length = 0x50;

    auto code = reinterpret_cast<const uint8_t*>(start);
    size_t cmp = SIZE_MAX;

    for (size_t i = 0; i + 4 <= length; i++)
    {
        if (code[i] == 0x83 && code[i + 1] == 0x79 && code[i + 2] == 0x10 && code[i + 3] == 0x00)
        {
            cmp = i;
            break;
        }
    }

    if (cmp == SIZE_MAX)
        return false;

    uintptr_t cold = 0;

    for (size_t j = cmp + 4; j + 2 <= length && j < cmp + 12; j++)
    {
        if (code[j] == 0x78)
        {
            cold = start + j + 2 + static_cast<int8_t>(code[j + 1]);
            break;
        }

        if (code[j] == 0x0F && code[j + 1] == 0x88 && j + 6 <= length)
        {
            int32_t rel = 0;
            memcpy(&rel, code + j + 2, sizeof(rel));

            cold = start + j + 6 + rel;
            break;
        }
    }

    // the cold block usually closes the function, so only the bytes up to the end are readable
    if (cold < start || cold + 13 > end)
        return false;

    auto block = reinterpret_cast<const uint8_t*>(cold);
    size_t available = end - cold;

    for (size_t k = 0; k + 10 <= available && k <= 14; k++)
    {
        bool rex = block[k] == 0x48 || block[k] == 0x49;
        bool mov_imm64 = block[k + 1] >= 0xB8 && block[k + 1] <= 0xBF;

        if (!rex || !mov_imm64)
            continue;

        memcpy(&hash, block + k + 2, sizeof(hash));
        return true;
    }

    return false;
}

native_handler natives::find(native_id id)
{
    return find(static_cast<uint64_t>(id));
}

native_handler natives::find(uint64_t hash)
{
    auto found = m_handlers.find(hash);
    if (found == m_handlers.end())
        return nullptr;

    return found->second;
}

void natives::begin(native_id id)
{
    m_current_id = id;
    m_current = find(id);
    m_arg_count = 0;

    memset(m_args, 0, sizeof(m_args));
    memset(m_result, 0, sizeof(m_result));
}

bool natives::end()
{
    if (!m_current)
        return false;

    // handlers touch game state the script thread owns, so calls only happen inside the tick
    if (!m_callable)
    {
        if (m_fail_count++ < 10)
            console::get().log(log_level::warn, "native call refused outside the script tick");

        return false;
    }

    native_context context {};
    context.m_args = m_args;
    context.m_result = m_result;
    context.m_arg_count = m_arg_count;
    context.m_result_count = 4;

    if (m_trace && m_current_id != native_id::get_frame_count)
    {
        console::get().log(log_level::info, "native 0x%016llX argc=%d args: %llX %llX %llX %llX", static_cast<uint64_t>(m_current_id), m_arg_count, m_args[0], m_args[1], m_args[2], m_args[3]);
    }

    m_current(&context);

    if (m_trace && m_current_id != native_id::get_frame_count)
        console::get().field("returned", "%llX %llX", m_result[0], m_result[1]);

    return true;
}