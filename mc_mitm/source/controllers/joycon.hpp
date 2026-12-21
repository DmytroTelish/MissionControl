// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "switch_analog_stick.hpp"
#include "switch_buttons.hpp"
#include "switch_device_info.hpp"

namespace ams::controller::joycon {

    constexpr const SwitchDeviceInfo &NextProfile(const SwitchDeviceInfo &current) {
        if (current.device_type == SwitchDevices::ProController.device_type)
            return SwitchDevices::JoyConRight;
        if (current.device_type == SwitchDevices::JoyConRight.device_type)
            return SwitchDevices::JoyConLeft;
        return SwitchDevices::ProController;
    }

    class ModeSwitch {
        private:
            static constexpr s64 HoldTimeMs = 1500;
            s64 m_started_ms = -1;
            SwitchButtons m_held;
            bool m_armed = false;

        public:
            constexpr bool Update(SwitchButtons buttons, s64 now_ms) {
                constexpr auto sticks = SwitchButton::StickL | SwitchButton::StickR;
                constexpr auto alternate = SwitchButton::L | SwitchButton::R | SwitchButton::A | SwitchButton::B;

                // Edge-only controllers may not send another report until release.
                // Only accept the same chord or a clean release of its buttons.
                const bool held = m_held.Any() && m_held.All(buttons) && now_ms - m_started_ms >= HoldTimeMs;
                if (buttons != m_held) {
                    m_held.Reset();
                    if (m_armed && (buttons == sticks || buttons == alternate)) {
                        m_held = buttons;
                        m_started_ms = now_ms;
                    }
                }

                if (held) {
                    m_held.Reset();
                    m_armed = false;
                }
                if (!buttons.Any(sticks | alternate))
                    m_armed = true;
                return held;
            }
    };

    enum class MotionGrip : u8 { Sideways, Upright };

    constexpr auto GripShoulders = SwitchButton::L | SwitchButton::R;

    // Some drivers map their D-pad directly to the stick.
    constexpr bool IsUprightShortcut(SwitchButtons buttons) {
        return buttons == (GripShoulders | SwitchButton::Up) || buttons == (GripShoulders | SwitchButton::Plus);
    }

    constexpr bool IsSidewaysShortcut(SwitchButtons buttons) {
        return buttons == (GripShoulders | SwitchButton::Right) || buttons == (GripShoulders | SwitchButton::Minus);
    }

    // Pro and upright left share a frame. The right IMU reverses Y and Z.
    // Keep the sideways frame for games that expect the rail facing forward.
    constexpr utils::Vec3d<float> RotateMotion(utils::Vec3d<float> v, bool left, MotionGrip grip) {
        if (grip == MotionGrip::Upright) {
            if (left)
                return v;
            return {v.x, -v.y, -v.z};
        }
        if (left)
            return {v.y, -v.x, v.z};
        return {-v.y, -v.x, -v.z};
    }

    constexpr void MapHorizontal(bool left, SwitchButtons &buttons, SwitchAnalogStick &left_stick, SwitchAnalogStick &right_stick) {
        using Button = SwitchButton;
        const auto source = buttons;
        buttons.Reset();

        // Use the D-pad as an alternative to the physical left stick.
        if (source.Any(Button::Left | Button::Right | Button::Up | Button::Down)) {
            constexpr auto min = SwitchAnalogStick::MinimumValue;
            constexpr auto max = SwitchAnalogStick::MaximumValue;
            constexpr auto center = SwitchAnalogStick::CenterValue;
            left_stick.SetValues(center, center);
            if (source.Test(Button::Left))  left_stick.SetX(min);
            if (source.Test(Button::Right)) left_stick.SetX(max);
            if (source.Test(Button::Down))  left_stick.SetY(min);
            if (source.Test(Button::Up))    left_stick.SetY(max);
        }

        const bool join = source.All(Button::Minus | Button::Plus);
        buttons.Assign(left ? Button::LeftSL : Button::RightSL, join || source.Test(Button::L));
        buttons.Assign(left ? Button::LeftSR : Button::RightSR, join || source.Test(Button::R));
        buttons.Assign(left ? Button::L : Button::R, source.Test(Button::ZL));
        buttons.Assign(left ? Button::ZL : Button::ZR, source.Test(Button::ZR));
        buttons.Assign(left ? Button::StickL : Button::StickR, source.Test(Button::StickL));
        buttons.Assign(left ? Button::Minus : Button::Plus, !join && source.Any(Button::Minus | Button::Plus));

        // Project the face-button diamond and stick into the upright wire layout.
        if (left) {
            buttons.Assign(Button::Down,  source.Test(Button::A));
            buttons.Assign(Button::Left,  source.Test(Button::B));
            buttons.Assign(Button::Right, source.Test(Button::X));
            buttons.Assign(Button::Up,    source.Test(Button::Y));
            buttons.Assign(Button::Capture, source.Test(Button::Capture));
            left_stick.SetValues(left_stick.GetY(), left_stick.GetXInverted());
            right_stick.SetValues(0, 0);
        } else {
            buttons.Assign(Button::X, source.Test(Button::A));
            buttons.Assign(Button::A, source.Test(Button::B));
            buttons.Assign(Button::Y, source.Test(Button::X));
            buttons.Assign(Button::B, source.Test(Button::Y));
            buttons.Assign(Button::Home, source.Test(Button::Home));
            right_stick.SetValues(left_stick.GetYInverted(), left_stick.GetX());
            left_stick.SetValues(0, 0);
        }
    }

}
