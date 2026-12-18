#include "demux/core/InputBindings.h"

namespace Demux::input {

namespace {

constexpr bool RowsFollowActionOrder()
{
    for (std::size_t i = 0; i < kBindings.size(); ++i)
    {
        if (kBindings[i].action != Action(i))
        {
            return false;
        }
    }
    return true;
}

static_assert(RowsFollowActionOrder(), "kBindings must have one row per Action, in Action order.");

bool IsAxisPast(const AxisBinding& binding, int gamepad)
{
    if (binding.axis == kNoAxis.axis)
    {
        return false;
    }

    const float value = aether::core::get_gamepad_axis(binding.axis, gamepad);
    return binding.threshold < 0.f ? value <= binding.threshold : value >= binding.threshold;
}

}

bool IsDown(Action action)
{
    const Binding& binding = BindingOf(action);

    for (const Key key : binding.keys)
    {
        if (key != kNoKey && aether::core::is_key_down(key))
        {
            return true;
        }
    }

    for (int gamepad = 0; gamepad < kGamepadSlots; ++gamepad)
    {
        for (const Pad button : binding.buttons)
        {
            if (button != kNoButton && aether::core::is_gamepad_button_pressed(button, gamepad))
            {
                return true;
            }
        }

        if (IsAxisPast(binding.axis, gamepad))
        {
            return true;
        }
    }

    return false;
}

bool IsJustPressed(Action action)
{
    const Binding& binding = BindingOf(action);

    for (const Key key : binding.keys)
    {
        if (key != kNoKey && aether::core::is_key_just_pressed(key))
        {
            return true;
        }
    }

    for (int gamepad = 0; gamepad < kGamepadSlots; ++gamepad)
    {
        for (const Pad button : binding.buttons)
        {
            if (button != kNoButton && aether::core::is_gamepad_button_just_pressed(button, gamepad))
            {
                return true;
            }
        }
    }

    return false;
}

}
