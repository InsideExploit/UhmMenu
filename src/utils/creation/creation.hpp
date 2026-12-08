#pragma once

#include <cstdint>

#include "utils/natives/natives.hpp"

// the creators and the outfit request are async natives that take a managed
// task type token only the game's scripts know. this module hooks them, keeps a
// copy of the arguments the game passes, and stores that copy next to the dll so
// the menu can replay those calls with its own model, position or outfit
enum class creation_kind
{
    vehicle,
    ped,
    ped_from_model,
    give_item,
    outfit,
    count,
};

struct captured_call
{
    bool m_seen = false;
    int32_t m_argc = 0;
    uint64_t m_args[16] = {};
};

class creation
{
public:
    static creation& get();

    bool init();
    void shutdown();

    bool learned(creation_kind kind) const;
    const captured_call& call(creation_kind kind) const;

    // calls the creator with a replayed argument block and returns the task object, null when the game refused it
    void* replay(creation_kind kind, uint64_t* args, int32_t argc);

    // state byte of a task object, final from task_state_final up; the result cells follow the header
    static constexpr int32_t task_state_offset = 18;
    static constexpr int32_t task_state_final = 5;
    static constexpr int32_t task_result_offset = 40;

    uint32_t outfit(int32_t index) const;

    static constexpr int32_t max_outfits = 32;

    // the player ped is compared against the outfit requests so only the player's outfits are kept
    entity_ref m_player {};
    int32_t m_outfit_count = 0;

private:
    creation() = default;

    creation(const creation&) = delete;
    creation& operator=(const creation&) = delete;

    struct hook_entry
    {
        native_id m_id = native_id::get_frame_count;
        native_handler m_target = nullptr;
        native_handler m_original = nullptr;
    };

    template<int index>
    static void detour(native_context* context);

    void on_call(creation_kind kind, native_context* context);
    void remember_outfit(uint32_t outfit);

    void build_path();
    void load();
    void save();

    hook_entry m_hooks[static_cast<int>(creation_kind::count)];
    captured_call m_calls[static_cast<int>(creation_kind::count)];

    uint32_t m_outfits[max_outfits] = {};
    wchar_t m_path[260] = {};
    bool m_dirty = false;
};