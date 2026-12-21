// SPDX-License-Identifier: GPL-2.0-only
#include "joycon.hpp"
#include "switch_sixaxis_processor.hpp"
#include <cstdio>

using namespace ams;
using namespace ams::controller;
using namespace ams::controller::joycon;
using B = SwitchButton;

// In several HID layouts the first stick starts immediately after the report ID.
static_assert(alignof(AnalogStick<u16>) == 1 && sizeof(AnalogStick<u16>) == 4);
static_assert(alignof(AnalogStick<s16>) == 1 && sizeof(AnalogStick<s16>) == 4);

void CheckShortcut(SwitchButtons chord) {
    ModeSwitch shortcut;
    assert(!shortcut.Update(chord, 0)); // Already pressed on connection
    assert(!shortcut.Update(chord, 2000));
    assert(!shortcut.Update({}, 2100));
    assert(!shortcut.Update(chord, 2200));
    assert(!shortcut.Update(chord, 3699));
    assert(!shortcut.Update(chord | B::X, 3700)); // Interrupted
    assert(!shortcut.Update(chord, 4000));
    assert(shortcut.Update(chord, 5500));
    assert(!shortcut.Update(chord, 8000));
    assert(!shortcut.Update({}, 8200));
    assert(!shortcut.Update(chord, 8300));
    assert(shortcut.Update({}, 10000)); // Release is the next report
}

void CheckLayout(bool left) {
    SwitchAnalogStick l, r;
    for (auto join : {B::L | B::R, B::Minus | B::Plus}) {
        MapHorizontal(left, join, l, r);
        assert(join == (left ? B::LeftSL | B::LeftSR : B::RightSL | B::RightSR));
    }
    const B faces[] = {B::A, B::B, B::X, B::Y};
    const B left_faces[] = {B::Down, B::Left, B::Right, B::Up};
    const B right_faces[] = {B::X, B::A, B::Y, B::B};
    for (size_t i = 0; i < std::size(faces); ++i) {
        SwitchButtons buttons = faces[i];
        MapHorizontal(left, buttons, l, r);
        assert(buttons == (left ? left_faces[i] : right_faces[i]));
    }
    for (int x = 0; x <= 4095; ++x) {
        const int y = (x * 37 + 23) % 4096;
        l.SetValues(x, y);
        r.SetValues(123, 345);
        SwitchButtons buttons = B::StickL;
        MapHorizontal(left, buttons, l, r);
        const auto active = left ? l : r;
        const auto unused = left ? r : l;
        assert(active.GetX() == (left ? y : 4095 - y));
        assert(active.GetY() == (left ? 4095 - x : x));
        assert(unused.GetX() == 0 && unused.GetY() == 0);
        assert(buttons == (left ? B::StickL : B::StickR));
    }
    auto buttons = B::Right | B::Up;
    MapHorizontal(left, buttons, l, r);
    const auto active = left ? l : r;
    assert(buttons.None());
    assert(active.GetX() == (left ? 4095 : 0) && active.GetY() == (left ? 0 : 4095));
}

void CheckGrip(bool left) {
    SwitchSixAxisProcessor imu(left ? SwitchDevices::JoyConLeft : SwitchDevices::JoyConRight);
    imu.SetSensorSleepMode(SwitchImuSensorSleepMode::Active);
    const auto shoulders = B::L | B::R;
    assert(!imu.SelectGrip(shoulders | B::Up)); // No motion input from the driver yet
    const auto forward = [&] {
        imu.Update({0.25f, 0, 0.9682458f}, {0, 10, 0});
        return imu.GetState().standard;
    };
    const auto sideways = forward();
    assert(sideways.accel_2.y == -1024 && sideways.accel_2.x == 0);
    assert(sideways.gyro_2.x == (left ? 142 : -142));
    assert(!imu.SelectGrip(B::Up));
    assert(!imu.SelectGrip(shoulders | B::Up | B::A));
    assert(!imu.SelectGrip(shoulders | B::Down));
    assert(imu.SelectGrip(shoulders | B::Up));
    const auto upright = forward();
    assert(upright.accel_2.x == 1024 && upright.accel_2.y == 0);
    assert(upright.accel_2.z == sideways.accel_2.z);
    assert(upright.gyro_2.y == (left ? 142 : -142) && upright.gyro_2.x == 0);

    // Tilt in both directions around the controller's lateral axis. The
    // upright Joy-Con's longitudinal acceleration must retain its magnitude.
    for (int sign : {-1, 1}) {
        const float angle = sign * 20.0f * std::numbers::pi_v<float> / 180.0f;
        imu.Update({std::sin(angle), 0, std::cos(angle)}, {0, sign * 10.0f, 0});
        const auto sample = imu.GetState().standard;
        assert(sample.accel_2.x == sign * 1400 && sample.accel_2.y == 0);
        assert(sample.accel_2.z == (left ? 3848 : -3848));
        assert(sample.gyro_2.x == 0 && sample.gyro_2.y == sign * (left ? 142 : -142));
    }

    imu.SetSensorSleepMode(SwitchImuSensorSleepMode::ActiveDscaleMode2);
    os::now += 5000000;
    imu.Update({0.25f, 0, 0.9682458f}, {0, 10, 0});
    const auto packed = imu.GetState().dscale.mode2;
    assert(packed.accel_2.x == 1024 && packed.accel_2.y == 0);
    assert(packed.last_sample_0 == 0 && packed.last_sample_1h != 0);
    imu.SetSensorSleepMode(SwitchImuSensorSleepMode::Active);
    assert(imu.SelectGrip(shoulders | B::Right));
    assert(forward().accel_2.y == -1024);
    assert(imu.SelectGrip(shoulders | B::Plus));
    assert(forward().accel_2.x == 1024);
    assert(imu.SelectGrip(shoulders | B::Minus));
    assert(forward().accel_2.y == -1024);
    SwitchSixAxisProcessor pro;
    pro.Update({1, 0, 0}, {});
    assert(!pro.SelectGrip(shoulders | B::Up));
}

void CheckMotion(bool left) {
    SwitchSixAxisProcessor imu(left ? SwitchDevices::JoyConLeft : SwitchDevices::JoyConRight);
    imu.SetSensorSleepMode(SwitchImuSensorSleepMode::Active);
    imu.Update({1, 2, 3}, {1, 2, 3});
    const auto standard = imu.GetState().standard;
    assert(standard.accel_0.x == (left ? 8192 : -8192));
    assert(standard.accel_1.y == -4096 && standard.accel_2.z == (left ? 12288 : -12288));
    assert(standard.gyro_0.x == (left ? 28 : -28) && standard.gyro_1.y == -14);
    assert(standard.gyro_2.z == (left ? 42 : -42));

    imu.SetSensorSleepMode(SwitchImuSensorSleepMode::ActiveDscaleMode2);
    os::now += 5000000; // 5 ms between motion reports
    imu.Update({1, 2, 3}, {1, 2, 3});
    const auto packed = imu.GetState().dscale.mode2;
    assert(packed.mode == 2 && packed.timestamp_count == 3);
    assert(packed.accel_0.x == standard.accel_0.x && packed.accel_2.z == standard.accel_2.z);
    int qx = packed.last_sample_0;
    if (qx & (1 << 20)) qx -= 1 << 21;
    assert(packed.max_index == 3 && qx == (left ? 91 : -92));
}

int main() {
    static_assert(NextProfile(SwitchDevices::ProController).device_type == 2);
    static_assert(NextProfile(SwitchDevices::JoyConRight).device_type == 1);
    static_assert(NextProfile(SwitchDevices::JoyConLeft).device_type == 6);
    CheckShortcut(B::StickL | B::StickR);
    CheckShortcut(B::L | B::R | B::A | B::B);
    for (bool left : {false, true}) {
        CheckLayout(left);
        CheckMotion(left);
        CheckGrip(left);
    }
    std::puts("Passed Joy-Con shortcuts, buttons, 8192 stick vectors, both motion grips and both encodings");
}
