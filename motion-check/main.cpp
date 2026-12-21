// SPDX-License-Identifier: GPL-2.0-only
#include <switch.h>
#include "view.hpp"

namespace {
    constexpr u32 Left = HidNpadStyleTag_NpadJoyLeft;
    constexpr u32 Right = HidNpadStyleTag_NpadJoyRight;
    constexpr u32 Pro = HidNpadStyleTag_NpadFullKey;
    constexpr u64 ResetL = HidNpadButton_AnySL | HidNpadButton_L;
    constexpr u64 ResetR = HidNpadButton_AnySR | HidNpadButton_R;

    struct Source {
        int player = -1;
        u32 style = 0;
        HidSixAxisSensorHandle handle{};
        bool started = false;
        u64 last_number = 0, last_time = 0;

        void Stop() {
            if (started) hidStopSixAxisSensor(handle);
            started = false;
        }

        void Select(int index, u32 tag) {
            Stop();
            player = index;
            style = tag;
            last_number = last_time = 0;
            if (index < 0) return;
            auto id = static_cast<HidNpadIdType>(HidNpadIdType_No1 + index);
            auto rc = hidGetSixAxisSensorHandles(&handle, 1, id, static_cast<HidNpadStyleTag>(tag));
            started = R_SUCCEEDED(rc) && R_SUCCEEDED(hidStartSixAxisSensor(handle));
        }

        void Read(tilt::Meter &meter, u64 now) {
            if (!started) return;
            HidSixAxisSensorState samples[17];
            size_t n = hidGetSixAxisSensorStates(handle, samples, 17);
            // libnx returns newest first. Skip stale samples from before start.
            if (!last_time && n) n = 1;
            while (n) {
                const auto &s = samples[--n];
                if (!(s.attributes & HidSixAxisSensorAttribute_IsConnected)) continue;
                if (last_time && s.sampling_number <= last_number) continue;
                const auto &a = s.acceleration;
                if (meter.Push(a.x, a.y, a.z, now)) {
                    last_time = now;
                    last_number = s.sampling_number;
                }
            }
        }
    };
}

int main() {
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    PadState pads[8];
    for (int i=0; i<8; ++i) padInitializeWithMask(&pads[i], 1ULL << i);
    PadState all;
    padInitializeAny(&all);

    Framebuffer fb{};
    if (R_FAILED(framebufferCreate(&fb, nwindowGetDefault(), 1280, 720, PIXEL_FORMAT_RGBA_8888, 2))) return 1;
    if (R_FAILED(framebufferMakeLinear(&fb))) {
        framebufferClose(&fb);
        return 1;
    }
    const auto *font = static_cast<const uint16_t*>(consoleGetDefault()->font.gfx);
    static tilt::Meter meter;
    Source source;

    while (appletMainLoop()) {
        padUpdate(&all);
        if (padGetButtonsDown(&all) & (HidNpadButton_Plus | HidNpadButton_Minus)) break;

        int pick = -1;
        u32 style = 0;
        bool reset = false;
        for (int i=0; i<8; ++i) {
            auto *pad = &pads[i];
            padUpdate(pad);
            const u32 tag = padGetStyleSet(pad) & (Left | Right | Pro);
            if (!tag || !padIsConnected(pad)) continue;
            const u64 held = padGetButtons(pad);
            const bool pressed = (held & ResetL) && (held & ResetR) && (padGetButtonsDown(pad) & (ResetL | ResetR));
            if (!reset && (pressed || i == source.player || pick < 0 || (pick != source.player && style == Pro && tag != Pro))) {
                pick = i;
                style = tag;
                reset = pressed;
            }
        }

        const u64 now = armTicksToNs(armGetSystemTick()) / 1000000;
        if (source.player != pick || source.style != style || (reset && !source.started)) {
            source.Select(pick, style);
            meter.Reset();
        }
        source.Read(meter, now);
        if (reset) meter.Reset();
        char label[24] = "NO CONTROLLER";
        if (pick >= 0)
            std::snprintf(label, sizeof(label), "P%d / %s", pick+1, style == Left ? "JOY-CON L" : style == Right ? "JOY-CON R" : "PRO CONTROLLER");
        const char *notice = nullptr;
        if (pick < 0) notice = "Waiting for a controller";
        else if (!source.started) notice = "Sensor unavailable. Press both shoulders to retry.";
        else if (!meter.count || now-source.last_time > 500) {
            notice = "Waiting for motion data. Check motion support and settings.";
            meter.Reset();
        }

        u32 stride;
        auto *pixels = static_cast<uint32_t*>(framebufferBegin(&fb, &stride));
        tilt::View view{pixels, stride / 4, font};
        view.Draw(meter, label, notice);
        framebufferEnd(&fb);
    }

    source.Stop();
    framebufferClose(&fb);
    return 0;
}
