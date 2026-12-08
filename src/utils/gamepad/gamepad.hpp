#pragma once

#include <cstdint>

struct _XINPUT_STATE;

class gamepad
{
public:
    static gamepad& get();

    bool init();
    void shutdown();

    // polls the first connected controller; call once per tick before reading buttons
    void update();

    bool down(uint16_t button) const;
    bool pressed(uint16_t button) const;

    // left stick axes in -1..1 with the dead zone removed, triggers in 0..1
    float left_x() const;
    float left_y() const;
    float left_trigger() const;
    float right_trigger() const;

    bool m_connected = false;

private:
    gamepad() = default;

    gamepad(const gamepad&) = delete;
    gamepad& operator=(const gamepad&) = delete;

    void read(const _XINPUT_STATE& state);
    float axis(int16_t raw) const;

    uint16_t m_buttons = 0;
    uint16_t m_previous = 0;
    int16_t m_left_x = 0;
    int16_t m_left_y = 0;
    uint8_t m_left_trigger = 0;
    uint8_t m_right_trigger = 0;
    uint32_t m_last_poll = 0;
    uint32_t m_user_index = 0;
};