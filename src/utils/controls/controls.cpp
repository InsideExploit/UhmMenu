#include "controls.hpp"
#include "utils/console/console.hpp"
#include "utils/hash/hash.hpp"
#include "utils/natives/natives.hpp"

#define PAD_INDEX 0

controls& controls::get()
{
    static controls instance;
    return instance;
}

void controls::add(const char* name, bool blocked)
{
    control_action action;
    action.m_name = name;
    action.m_hash = joaat(name);
    action.m_blocked = blocked;

    m_actions.push_back(action);
}

bool controls::init()
{
    m_actions.clear();

    // kept enabled: movement, camera, sprint, combat
    const char* free_actions[] =
    {
        "INPUT_MOVE_LR", "INPUT_MOVE_UD", "INPUT_MOVE_UP_ONLY", "INPUT_MOVE_DOWN_ONLY", "INPUT_MOVE_LEFT_ONLY", "INPUT_MOVE_RIGHT_ONLY",
        "INPUT_LOOK_LR", "INPUT_LOOK_UD", "INPUT_LOOK_UP_ONLY", "INPUT_LOOK_DOWN_ONLY", "INPUT_LOOK_LEFT_ONLY", "INPUT_LOOK_RIGHT_ONLY",
        "INPUT_SPRINT", "INPUT_DUCK", "INPUT_ATTACK", "INPUT_AIM", "INPUT_RELOAD", "INPUT_COVER", "INPUT_LOOK_BEHIND",
        "INPUT_VEH_MOVE_LR", "INPUT_VEH_MOVE_UD", "INPUT_VEH_ACCELERATE", "INPUT_VEH_BRAKE", "INPUT_VEH_HANDBRAKE", "INPUT_VEH_HORN",
        "INPUT_VEH_LOOK_BEHIND", "INPUT_VEH_AIM", "INPUT_VEH_ATTACK", "INPUT_VEH_ATTACK2", "INPUT_VEH_DUCK",
        "INPUT_MELEE_ATTACK_LIGHT", "INPUT_MELEE_ATTACK_HEAVY", "INPUT_MELEE_ATTACK_ALTERNATE", "INPUT_MELEE_BLOCK",
        "INPUT_NEXT_CAMERA", "INPUT_SPECIAL_ABILITY", "INPUT_SPECIAL_ABILITY_SECONDARY", "INPUT_DIVE",
    };

    // blocked while the menu is open: jump, phone, frontend, interaction, wheels, enter and pickups
    const char* blocked_actions[] =
    {
        "INPUT_JUMP",
        "INPUT_PHONE", "INPUT_CELLPHONE_UP", "INPUT_CELLPHONE_DOWN", "INPUT_CELLPHONE_LEFT", "INPUT_CELLPHONE_RIGHT",
        "INPUT_CELLPHONE_SELECT", "INPUT_CELLPHONE_CANCEL", "INPUT_CELLPHONE_OPTION", "INPUT_CELLPHONE_EXTRA_OPTION",
        "INPUT_CELLPHONE_SCROLL_FORWARD", "INPUT_CELLPHONE_SCROLL_BACKWARD",
        "INPUT_FRONTEND_UP", "INPUT_FRONTEND_DOWN", "INPUT_FRONTEND_LEFT", "INPUT_FRONTEND_RIGHT",
        "INPUT_FRONTEND_RUP", "INPUT_FRONTEND_RDOWN", "INPUT_FRONTEND_RLEFT", "INPUT_FRONTEND_RRIGHT",
        "INPUT_FRONTEND_ACCEPT", "INPUT_FRONTEND_CANCEL", "INPUT_FRONTEND_X", "INPUT_FRONTEND_Y",
        "INPUT_FRONTEND_LB", "INPUT_FRONTEND_RB", "INPUT_FRONTEND_LT", "INPUT_FRONTEND_RT", "INPUT_FRONTEND_LS", "INPUT_FRONTEND_RS",
        "INPUT_FRONTEND_PAUSE", "INPUT_FRONTEND_PAUSE_ALTERNATE", "INPUT_FRONTEND_SELECT", "INPUT_FRONTEND_DELETE",
        "INPUT_FRONTEND_AXIS_X", "INPUT_FRONTEND_AXIS_Y", "INPUT_FRONTEND_RIGHT_AXIS_X", "INPUT_FRONTEND_RIGHT_AXIS_Y",
        "INPUT_SCRIPT_PAD_UP", "INPUT_SCRIPT_PAD_DOWN", "INPUT_SCRIPT_PAD_LEFT", "INPUT_SCRIPT_PAD_RIGHT",
        "INPUT_SCRIPT_RUP", "INPUT_SCRIPT_RDOWN", "INPUT_SCRIPT_RLEFT", "INPUT_SCRIPT_RRIGHT", "INPUT_SCRIPT_SELECT",
        "INPUT_SCRIPT_LB", "INPUT_SCRIPT_RB", "INPUT_SCRIPT_LT", "INPUT_SCRIPT_RT", "INPUT_SCRIPT_LS", "INPUT_SCRIPT_RS",
        "INPUT_GAME_MENU_ACCEPT", "INPUT_GAME_MENU_CANCEL", "INPUT_GAME_MENU_UP", "INPUT_GAME_MENU_DOWN",
        "INPUT_GAME_MENU_LEFT", "INPUT_GAME_MENU_RIGHT", "INPUT_GAME_MENU_OPTION", "INPUT_GAME_MENU_EXTRA_OPTION",
        "INPUT_GAME_MENU_TAB_LEFT", "INPUT_GAME_MENU_TAB_RIGHT", "INPUT_GAME_MENU_LS", "INPUT_GAME_MENU_RS",
        "INPUT_GAME_MENU_STICK_UP", "INPUT_GAME_MENU_STICK_DOWN", "INPUT_GAME_MENU_STICK_LEFT", "INPUT_GAME_MENU_STICK_RIGHT",
        "INPUT_GAME_MENU_SCROLL_FORWARD", "INPUT_GAME_MENU_SCROLL_BACKWARD",
        "INPUT_HUD_SPECIAL", "INPUT_HUD_MAP", "INPUT_HUD_INTERACT", "INPUT_HUD_SELECT", "INPUT_HUD_PAUSE",
        "INPUT_INTERACTION_MENU", "INPUT_CHARACTER_WHEEL", "INPUT_MAP", "INPUT_MULTIPLAYER_INFO",
        "INPUT_WEAPON_WHEEL_UD", "INPUT_WEAPON_WHEEL_LR", "INPUT_WEAPON_WHEEL_NEXT", "INPUT_WEAPON_WHEEL_PREV",
        "INPUT_SELECT_WEAPON", "INPUT_SELECT_NEXT_WEAPON", "INPUT_SELECT_PREV_WEAPON",
        "INPUT_OPEN_WHEEL_MENU", "INPUT_OPEN_SATCHEL_MENU", "INPUT_OPEN_JOURNAL", "INPUT_OPEN_EMOTE_WHEEL",
        "INPUT_OPEN_PLAYER_MENU", "INPUT_QUICK_SHORTCUT_MENU", "INPUT_QUICK_SELECT",
        "INPUT_ENTER", "INPUT_VEH_EXIT", "INPUT_PICKUP", "INPUT_CONTEXT", "INPUT_CONTEXT_SECONDARY", "INPUT_CONTEXT_A", "INPUT_CONTEXT_B",
        "INPUT_CONTEXT_X", "INPUT_CONTEXT_Y", "INPUT_TALK", "INPUT_ARREST", "INPUT_INTERACT", "INPUT_INTERACT_OPTION1", "INPUT_INTERACT_OPTION2",
        "INPUT_INTERACT_LOCKON", "INPUT_INTERACT_LOCKON_POS", "INPUT_INTERACT_LOCKON_NEG", "INPUT_INTERACT_HORSE_MENU", "INPUT_INTERACT_ANIMAL",
        "INPUT_FEED_INTERACT", "INPUT_FEED_INTERACT_HOLD", "INPUT_FEED_ACCEPT", "INPUT_FEED_CANCEL",
        "INPUT_CURSOR_ACCEPT", "INPUT_CURSOR_CANCEL", "INPUT_SKIP_CUTSCENE", "INPUT_ENTER_CHEAT_CODE",
        "INPUT_WHISTLE", "INPUT_DROP_WEAPON", "INPUT_DROP_AMMO", "INPUT_THROW_GRENADE", "INPUT_DETONATE",
        "INPUT_VEH_NEXT_RADIO", "INPUT_VEH_PREV_RADIO", "INPUT_VEH_RADIO_WHEEL", "INPUT_VEH_HEADLIGHT", "INPUT_VEH_CIN_CAM",
        "INPUT_SAVE_REPLAY_CLIP", "INPUT_REPLAY_START_STOP_RECORDING", "INPUT_REPLAY_START_STOP_RECORDING_SECONDARY",
        "INPUT_PUSH_TO_TALK", "INPUT_MP_TEXT_CHAT_ALL", "INPUT_EMOTE", "INPUT_EMOTE_WHEEL", "INPUT_PHOTO_MODE", "INPUT_CAMERA_PHOTO",
    };

    for (const char* name : free_actions)
        add(name, false);

    for (const char* name : blocked_actions)
        add(name, true);

    console::get().field("control actions", "%zu names, %zu blocked while open", m_actions.size(), sizeof(blocked_actions) / sizeof(blocked_actions[0]));

    return true;
}

void controls::shutdown()
{
    m_actions.clear();
}

void controls::block_menu_actions()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable)
        return;

    bool trace = invoker.m_trace;
    invoker.m_trace = false;

    for (const control_action& action : m_actions)
    {
        if (action.m_blocked)
            invoker.call_void(native_id::disable_control_action, PAD_INDEX, action.m_hash, true);
    }

    invoker.m_trace = trace;
}

void controls::probe()
{
    natives& invoker = natives::get();
    if (!invoker.m_callable)
        return;

    bool trace = invoker.m_trace;
    invoker.m_trace = false;

    for (const control_action& action : m_actions)
    {
        if (invoker.call<bool>(native_id::is_control_just_pressed, PAD_INDEX, action.m_hash))
            console::get().log(log_level::info, "control pressed: %s (0x%08X)%s", action.m_name, action.m_hash, action.m_blocked ? " [blocked]" : "");
    }

    invoker.m_trace = trace;
}