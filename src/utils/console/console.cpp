#include <Windows.h>

#include <cstdarg>
#include <cstdio>

#include "console.hpp"

console& console::get()
{
    static console instance;
    return instance;
}

bool console::init(const wchar_t* title, const wchar_t* log_path)
{
    if (log_path)
        _wfopen_s(&m_file, log_path, L"a");

    // when injected into a process started from a terminal we would inherit that
    // terminal, so the inherited console is dropped and a dedicated window is created
    if (GetConsoleWindow())
    {
        FreeConsole();
        m_detached = true;
    }

    if (!AllocConsole())
        return false;

    if (freopen_s(&m_stream, "CONOUT$", "w", stdout) != 0)
        return false;

    SetConsoleTitleW(title);

    HWND window = GetConsoleWindow();
    if (window)
    {
        ShowWindow(window, SW_SHOW);
        SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    }

    // the std handle can still point at the dropped console, so the new screen buffer is opened directly
    HANDLE out = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (!out || out == INVALID_HANDLE_VALUE)
        return false;

    SetStdHandle(STD_OUTPUT_HANDLE, out);

    DWORD mode = 0;
    if (!GetConsoleMode(out, &mode))
        return false;

    return SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
}

void console::shutdown()
{
    if (m_stream)
    {
        fclose(m_stream);
        m_stream = nullptr;
    }

    FreeConsole();

    if (m_detached)
    {
        AttachConsole(ATTACH_PARENT_PROCESS);
        m_detached = false;
    }

    if (m_file)
    {
        fclose(m_file);
        m_file = nullptr;
    }
}

void console::banner()
{
    static const char* lines[] =
    {
        R"(         __                                              )",
        R"(  __  __/ /_  ____ ___        ____ ___  ___  ____  __  __)",
        R"( / / / / __ \/ __ `__ \______/ __ `__ \/ _ \/ __ \/ / / /)",
        R"(/ /_/ / / / / / / / / /_____/ / / / / /  __/ / / / /_/ / )",
        R"(\__,_/_/ /_/_/ /_/ /_/     /_/ /_/ /_/\___/_/ /_/\__,_/  )",
    };

    static const int shades[] = { 51, 45, 39, 33, 27 };

    printf("\n");

    for (int i = 0; i < 5; i++)
        printf("\x1b[38;5;%dm%s\x1b[0m\n", shades[i], lines[i]);

    printf("\n");
    fflush(stdout);

    if (m_file)
    {
        fprintf(m_file, "\n==== uhm-menu session ====\n");
        fflush(m_file);
    }
}

void console::print_time()
{
    SYSTEMTIME t {};
    GetLocalTime(&t);

    printf("\x1b[90m%02d:%02d:%02d\x1b[0m ", t.wHour, t.wMinute, t.wSecond);
}

void console::write_file(const char* prefix, const char* text)
{
    if (!m_file)
        return;

    SYSTEMTIME t {};
    GetLocalTime(&t);

    fprintf(m_file, "%02d:%02d:%02d %s %s\n", t.wHour, t.wMinute, t.wSecond, prefix, text);
    fflush(m_file);
}

void console::log(log_level level, const char* fmt, ...)
{
    static const char* tags[] = { "[*]", "[+]", "[!]", "[-]" };
    static const char* colors[] = { "\x1b[96m", "\x1b[92m", "\x1b[93m", "\x1b[91m" };

    char msg[1024];

    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    int i = static_cast<int>(level);

    print_time();
    printf("%s%s\x1b[0m %s\n", colors[i], tags[i], msg);
    fflush(stdout);

    write_file(tags[i], msg);
}

void console::field(const char* name, const char* fmt, ...)
{
    char value[256];

    va_list args;
    va_start(args, fmt);
    vsnprintf(value, sizeof(value), fmt, args);
    va_end(args);

    print_time();
    printf("    \x1b[37m%-14s\x1b[90m>\x1b[0m \x1b[38;5;205m%s\x1b[0m\n", name, value);
    fflush(stdout);

    char line[320];
    snprintf(line, sizeof(line), "%-14s > %s", name, value);

    write_file("   ", line);
}