#pragma once

#include <cstdint>
#include <cstring>
#include <unordered_map>

#include "native_id.hpp"

// layout the vm builds on its stack before `call handler` (opcode 139), 24 bytes
struct native_context
{
    uint64_t* m_args;
    uint64_t* m_result;
    int32_t m_arg_count;
    int32_t m_result_count;
};

using native_handler = void (*)(native_context*);

// entities and vectors occupy two 8-byte cells on the script stack
struct entity_ref
{
    uint64_t m_low = 0;
    uint64_t m_high = 0;

    bool valid() const
    {
        return m_low != 0 || m_high != 0;
    }
};

struct vector3
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float pad = 0.0f;
};

class natives
{
public:
    static natives& get();

    bool init();
    void shutdown();

    native_handler find(native_id id);
    native_handler find(uint64_t hash);

    void begin(native_id id);
    bool end();

    template<typename T>
    void push(T value)
    {
        if (m_arg_count >= max_args)
            return;

        m_args[m_arg_count] = 0;
        memcpy(&m_args[m_arg_count], &value, sizeof(T) < 8 ? sizeof(T) : 8);
        m_arg_count++;
    }

    void push(bool value)
    {
        push(static_cast<int32_t>(value ? 1 : 0));
    }

    void push(const char* value)
    {
        push(reinterpret_cast<uint64_t>(value));
    }

    void push(entity_ref value)
    {
        push(value.m_low);
        push(value.m_high);
    }

    // vectors travel as two cells: x and y packed in the first, z and padding in the second
    void push(vector3 value)
    {
        uint64_t cells[2] {};
        memcpy(cells, &value, sizeof(cells));

        push(cells[0]);
        push(cells[1]);
    }

    template<typename R>
    R result()
    {
        R value {};
        memcpy(&value, m_result, sizeof(R) < sizeof(m_result) ? sizeof(R) : sizeof(m_result));
        return value;
    }

    template<typename R, typename... A>
    R call(native_id id, A... args)
    {
        begin(id);
        (push(args), ...);
        end();

        return result<R>();
    }

    template<typename... A>
    bool call_void(native_id id, A... args)
    {
        begin(id);
        (push(args), ...);

        return end();
    }

    size_t m_handler_count = 0;
    bool m_callable = false;
    bool m_trace = false;

    static constexpr int max_args = 32;

private:
    natives() = default;

    natives(const natives&) = delete;
    natives& operator=(const natives&) = delete;

    bool scan_handler(uintptr_t start, uintptr_t end, uint64_t& hash);

    std::unordered_map<uint64_t, native_handler> m_handlers;

    uint64_t m_args[max_args] {};
    uint64_t m_result[4] {};
    int32_t m_arg_count = 0;
    native_handler m_current = nullptr;
    native_id m_current_id = native_id::get_frame_count;
    uint32_t m_fail_count = 0;
};