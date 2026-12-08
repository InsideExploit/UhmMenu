#include <Windows.h>
#include <Xinput.h>

#include "gamepad.hpp"
#include "utils/console/console.hpp"

#define RECONNECT_INTERVAL_MS 2000

gamepad& gamepad::get()
{
    static gamepad instance;
    return instance;
}

bool gamepad::init()
{
    m_buttons = 0;
    m_previous = 0;
    m_connected = false;

    update();

    console::get().field("gamepad", m_connected ? "connected (user %u)" : "none connected", m_user_index);

    return true;
}

void gamepad::shutdown()
{
    m_buttons = 0;
    m_previous = 0;
    m_connected = false;
}

void gamepad::update()
{
    m_previous = m_buttons;

    XINPUT_STATE state {};

    if (m_connected && XInputGetState(m_user_index, &state) == ERROR_SUCCESS)
    {
        read(state);
        return;
    }

    // scanning disconnected slots is slow, so only retry every couple of seconds
    uint32_t now = GetTickCount();
    if (m_connected || now - m_last_poll >= RECONNECT_INTERVAL_MS)
    {
        m_last_poll = now;
        m_connected = false;

        for (uint32_t index = 0; index < XUSER_MAX_COUNT; ++index)
        {
            if (XInputGetState(index, &state) == ERROR_SUCCESS)
            {
                m_connected = true;
                m_user_index = index;
                read(state);
                return;
            }
        }
    }

    m_buttons = 0;
    m_left_x = 0;
    m_left_y = 0;
    m_left_trigger = 0;
    m_right_trigger = 0;
}

void gamepad::read(const XINPUT_STATE& state)
{
    m_buttons = state.Gamepad.wButtons;
    m_left_x = state.Gamepad.sThumbLX;
    m_left_y = state.Gamepad.sThumbLY;
    m_left_trigger = state.Gamepad.bLeftTrigger;
    m_right_trigger = state.Gamepad.bRightTrigger;
}

float gamepad::axis(int16_t raw) const
{
    float value = static_cast<float>(raw);
    float dead = static_cast<float>(XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);

    if (value > -dead && value < dead)
        return 0.0f;

    float sign = value < 0.0f ? -1.0f : 1.0f;
    float scaled = (sign * value - dead) / (32767.0f - dead);

    return sign * (scaled > 1.0f ? 1.0f : scaled);
}

float gamepad::left_x() const
{
    return axis(m_left_x);
}

float gamepad::left_y() const
{
    return axis(m_left_y);
}

float gamepad::left_trigger() const
{
    return m_left_trigger < XINPUT_GAMEPAD_TRIGGER_THRESHOLD ? 0.0f : m_left_trigger / 255.0f;
}

float gamepad::right_trigger() const
{
    return m_right_trigger < XINPUT_GAMEPAD_TRIGGER_THRESHOLD ? 0.0f : m_right_trigger / 255.0f;
}

bool gamepad::down(uint16_t button) const
{
    return (m_buttons & button) == button;
}

bool gamepad::pressed(uint16_t button) const
{
    return (m_buttons & button) != 0 && (m_previous & button) == 0;
}