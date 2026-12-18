#pragma once

// Every input the game reads, keyboard and gamepad. The keys are the original's; the gamepad
// layout and the debug keys are the port's. Game code asks for actions (IsDown /
// IsJustPressed), never for keys or buttons.

#include <aether/core/input.h>

#include <array>
#include <cstddef>

namespace Demux::input {

enum class Action
{
    // Player.
    MoveLeft,
    MoveRight,
    Down,
    Jump,
    DashLeft,
    DashRight,
    ShootPress,
    ShootHold,
    WeaponSlot1,
    WeaponSlot2,
    WeaponSlot3,
    WeaponSlot4,
    NextWeapon,

    // Screens.
    StartGame,
    OpenMenu,
    GameOverConfirm,

    // Menu.
    MenuBack,
    MenuPreviousSlot,
    MenuNextSlot,
    MenuRedistribute,
    MenuSelectUp,
    MenuSelectDown,
    MenuAssignPoint,
    MenuShowAllRooms,

    // Debug.
    DebugFpsCamera,
    DebugToggleAbilities,
    DebugPreviousRoom,
    DebugNextRoom,
    DebugTileDepth,
    DebugOverlay,
    DebugReloadTuning,

    Count,
};

inline constexpr std::array<Action, 4> kWeaponSlots = {
    Action::WeaponSlot1, Action::WeaponSlot2, Action::WeaponSlot3, Action::WeaponSlot4
};

/// aether keeps gamepads in slots 0-3; any of them drives the player.
inline constexpr int kGamepadSlots = 4;

/// True while any key, button or axis bound to the action is held, on any connected gamepad.
bool IsDown(Action action);

/// True on the update the action's key or button went down. Axes do not count.
bool IsJustPressed(Action action);

// Bindings -----------------------------------------------------------------------------------

using Key = aether::core::KeyCode;
using Pad = aether::core::GamepadButton;
using Axis = aether::core::GamepadAxis;

inline constexpr Key kNoKey = Key::NumKeys;
inline constexpr Pad kNoButton = Pad::NumButtons;

/// A stick or trigger past a threshold: a negative threshold fires at or below it (stick left
/// or up), a positive one at or above it (stick right or down, triggers).
struct AxisBinding
{
    Axis axis;
    float threshold;
};

inline constexpr AxisBinding kNoAxis = { Axis::NumAxes, 0.f };

// Half way: the original's controls are digital.
inline constexpr float kStickThreshold = 0.5f;
inline constexpr float kTriggerThreshold = 0.5f;

struct Binding
{
    Action action;
    std::array<Key, 2> keys;
    std::array<Pad, 2> buttons;
    AxisBinding axis;
};

// One row per action, in Action order.
inline constexpr std::array<Binding, std::size_t(Action::Count)> kBindings = { {
    // action                       keys                       gamepad buttons                      stick / trigger
    { Action::MoveLeft,             { Key::A, kNoKey },        { Pad::DPadLeft, kNoButton },        { Axis::LeftX, -kStickThreshold } },
    { Action::MoveRight,            { Key::D, kNoKey },        { Pad::DPadRight, kNoButton },       { Axis::LeftX, kStickThreshold } },
    { Action::Down,                 { Key::Down, kNoKey },     { Pad::DPadDown, kNoButton },        { Axis::LeftY, kStickThreshold } },
    { Action::Jump,                 { Key::Space, kNoKey },    { Pad::A, kNoButton },               kNoAxis },
    { Action::DashLeft,             { Key::Q, kNoKey },        { Pad::LeftShoulder, kNoButton },    kNoAxis },
    { Action::DashRight,            { Key::E, kNoKey },        { Pad::RightShoulder, kNoButton },   kNoAxis },
    { Action::ShootPress,           { Key::C, kNoKey },        { kNoButton, kNoButton },            kNoAxis },
    { Action::ShootHold,            { Key::V, kNoKey },        { Pad::X, kNoButton },               { Axis::TriggerRight, kTriggerThreshold } },
    { Action::WeaponSlot1,          { Key::N1, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::WeaponSlot2,          { Key::N2, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::WeaponSlot3,          { Key::N3, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::WeaponSlot4,          { Key::N4, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::NextWeapon,           { kNoKey, kNoKey },        { Pad::Y, kNoButton },               kNoAxis },

    { Action::StartGame,            { Key::Space, kNoKey },    { Pad::A, Pad::Start },              kNoAxis },
    { Action::OpenMenu,             { Key::Escape, kNoKey },   { Pad::Start, kNoButton },           kNoAxis },
    { Action::GameOverConfirm,      { Key::Space, Key::Enter }, { Pad::A, Pad::Start },             kNoAxis },

    { Action::MenuBack,             { Key::Escape, kNoKey },   { Pad::B, Pad::Start },              kNoAxis },
    { Action::MenuPreviousSlot,     { kNoKey, kNoKey },        { Pad::LeftShoulder, kNoButton },    kNoAxis },
    { Action::MenuNextSlot,         { kNoKey, kNoKey },        { Pad::RightShoulder, kNoButton },   kNoAxis },
    { Action::MenuRedistribute,     { Key::R, kNoKey },        { Pad::X, kNoButton },               kNoAxis },
    { Action::MenuSelectUp,         { Key::W, kNoKey },        { Pad::DPadUp, kNoButton },          kNoAxis },
    { Action::MenuSelectDown,       { Key::S, kNoKey },        { Pad::DPadDown, kNoButton },        kNoAxis },
    { Action::MenuAssignPoint,      { Key::Space, kNoKey },    { Pad::A, kNoButton },               kNoAxis },
    { Action::MenuShowAllRooms,     { Key::F9, kNoKey },       { kNoButton, kNoButton },            kNoAxis },

    { Action::DebugFpsCamera,       { Key::F2, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::DebugToggleAbilities, { Key::F3, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::DebugPreviousRoom,    { Key::F5, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::DebugNextRoom,        { Key::F6, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::DebugTileDepth,       { Key::F7, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::DebugOverlay,         { Key::F9, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
    { Action::DebugReloadTuning,    { Key::F4, kNoKey },       { kNoButton, kNoButton },            kNoAxis },
} };

constexpr const Binding& BindingOf(Action action)
{
    return kBindings[std::size_t(action)];
}

}
