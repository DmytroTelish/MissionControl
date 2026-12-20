// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "switch_analog_stick.hpp"
#include "switch_buttons.hpp"
#include "switch_device_info.hpp"

namespace ams::controller::dualsense {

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
            bool m_armed = false;

        public:
            constexpr bool Update(SwitchButtons buttons, s64 now_ms) {
                constexpr auto sticks = SwitchButton::StickL | SwitchButton::StickR;
                if (!buttons.Any(sticks))
                    m_armed = true;

                // Require a release after connecting and after each change.
                if (!m_armed || buttons != sticks) {
                    m_started_ms = -1;
                    return false;
                }
                if (m_started_ms < 0)
                    m_started_ms = now_ms;
                if (now_ms - m_started_ms < HoldTimeMs)
                    return false;

                m_armed = false;
                m_started_ms = -1;
                return true;
            }
    };

    // Orient calibrated vectors before the standard or dscale encoder sees them.
    // The right Joy-Con also reverses the vertical sensor axis.
    constexpr utils::Vec3d<float> RotateMotion(utils::Vec3d<float> sample, bool left) {
        if (left)
            return {sample.y, -sample.x, sample.z};
        return {-sample.y, -sample.x, -sample.z};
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

        buttons.Assign(left ? Button::LeftSL : Button::RightSL, source.Test(Button::L));
        buttons.Assign(left ? Button::LeftSR : Button::RightSR, source.Test(Button::R));
        buttons.Assign(left ? Button::L : Button::R, source.Test(Button::ZL));
        buttons.Assign(left ? Button::ZL : Button::ZR, source.Test(Button::ZR));
        buttons.Assign(left ? Button::StickL : Button::StickR, source.Test(Button::StickL));
        buttons.Assign(left ? Button::Minus : Button::Plus, source.Any(Button::Minus | Button::Plus));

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
