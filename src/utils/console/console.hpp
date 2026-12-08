#pragma once

#include <cstdio>

enum class log_level
{
    info,
    ok,
    warn,
    error,
};

class console
{
public:
    static console& get();

    bool init(const wchar_t* title, const wchar_t* log_path);
    void shutdown();
    void banner();

    void log(log_level level, const char* fmt, ...);
    void field(const char* name, const char* fmt, ...);

private:
    console() = default;

    console(const console&) = delete;
    console& operator=(const console&) = delete;

    void print_time();
    void write_file(const char* prefix, const char* text);

    bool m_detached = false;
    FILE* m_stream = nullptr;
    FILE* m_file = nullptr;
};