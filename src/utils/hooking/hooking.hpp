#pragma once

class hooking
{
public:
    static hooking& get();

    bool init();
    void shutdown();

    bool create(void* target, void* detour, void** original);
    bool remove(void* target);

private:
    hooking() = default;

    hooking(const hooking&) = delete;
    hooking& operator=(const hooking&) = delete;

    bool m_ready = false;
};