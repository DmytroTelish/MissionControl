// SPDX-License-Identifier: GPL-2.0-only
#include <switch.h>
#include "view.hpp"

namespace {
    constexpr u32 Left = HidNpadStyleTag_NpadJoyLeft;
    constexpr u32 Right = HidNpadStyleTag_NpadJoyRight;
    constexpr u32 Pro = HidNpadStyleTag_NpadFullKey;
    constexpr u64 ResetL = HidNpadButton_AnySL | HidNpadButton_L;
    constexpr u64 ResetR = HidNpadButton_AnySR | HidNpadButton_R;
    constexpr u64 Face = HidNpadButton_A | HidNpadButton_B | HidNpadButton_X | HidNpadButton_Y;
    constexpr u64 Arrows = HidNpadButton_Up | HidNpadButton_Down | HidNpadButton_Left | HidNpadButton_Right;

    struct Source {
        int player = -1;
        u32 style = 0;
        HidSixAxisSensorHandle handle{};
        bool started = false;
        u64 last_number = 0, last_time = 0;
        char label[24] = "NO CONTROLLER";

        void Stop() {
            if (started) hidStopSixAxisSensor(handle);
            started = false;
        }

        void Select(int index, u32 tag) {
            Stop();
            player = index;
            style = tag;
            last_number = last_time = 0;
            if (index < 0) {
                label[0] = 0;
                return;
            }
            std::snprintf(label, sizeof(label), "P%d / %s", index+1,
                          tag == Left ? "JOY-CON L" : tag == Right ? "JOY-CON R" : "PRO CONTROLLER");
            auto id = static_cast<HidNpadIdType>(HidNpadIdType_No1 + index);
            auto rc = hidGetSixAxisSensorHandles(&handle, 1, id, static_cast<HidNpadStyleTag>(tag));
            started = R_SUCCEEDED(rc) && R_SUCCEEDED(hidStartSixAxisSensor(handle));
        }

        void Read(tilt::Meter *meter, u64 now, hold::Trial *trial = nullptr, unsigned ms = 0) {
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
                if (meter && !meter->Push(a.x, a.y, a.z, now)) continue;
                last_time = now;
                last_number = s.sampling_number;
                if (trial) {
                    const auto &v = s.angular_velocity;
                    hold::Frame frame{ms,s.delta_time,{a.x,a.y,a.z},{v.x,v.y,v.z},{}};
                    for (int row=0; row<3; ++row)
                        for (int col=0; col<3; ++col)
                            frame.direction[3*row+col] = s.direction.direction[row][col];
                    trial->Add(frame,s.sampling_number);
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
    Source sources[2];
    Source &source = sources[0];
    static hold::Trial trials[2];
    hold::Result results[2]{};
    bool guided = false, finished = false;
    u64 start = 0;

    while (appletMainLoop()) {
        padUpdate(&all);
        if (padGetButtonsDown(&all) & (HidNpadButton_Plus | HidNpadButton_Minus)) break;

        int pick = -1, run = -1;
        u32 tags[8]{};
        u32 style = 0;
        bool reset = false;
        for (int i=0; i<8; ++i) {
            auto *pad = &pads[i];
            padUpdate(pad);
            const u32 tag = padGetStyleSet(pad) & (Left | Right | Pro);
            if (!tag || !padIsConnected(pad)) continue;
            tags[i] = tag;
            if (padGetButtonsDown(pad) & (Face | (tag==Left ? Arrows : 0))) run = i;
            const u64 held = padGetButtons(pad);
            const bool pressed = (held & ResetL) && (held & ResetR) && (padGetButtonsDown(pad) & (ResetL | ResetR));
            if (!reset && (pressed || i == source.player || pick < 0 || (pick != source.player && style == Pro && tag != Pro))) {
                pick = i;
                style = tag;
                reset = pressed;
            }
        }

        const u64 now = armTicksToNs(armGetSystemTick()) / 1000000;
        if (reset && guided) {
            guided = false;
            sources[1].Select(-1,0);
            meter.Reset();
        }
        if (run >= 0 && !reset && (!guided || finished)) {
            int other = -1;
            for (int i=0; i<8; ++i) {
                if (tags[i] && i!=run) { other=i; break; }
            }
            if (other>=0 && other<run) std::swap(other,run);
            // Stop both first. A retry can put a different pad in either column.
            for (auto &s : sources) s.Stop();
            source.Select(run,tags[run]);
            sources[1].Select(other,other<0 ? 0 : tags[other]);
            for (auto &trial : trials) trial.Reset();
            guided = true;
            finished = false;
            start = now;
        }
        const unsigned elapsed = unsigned(std::min<u64>(now-start,hold::End));
        const char *notice = nullptr;
        if (guided && !finished) {
            for (int i=0; i<2; ++i) {
                auto &s = sources[i];
                if (s.player<0) continue;
                if (tags[s.player]!=s.style) s.Stop();
                if (elapsed<hold::End) s.Read(nullptr,now,&trials[i],elapsed);
                else results[i] = s.started ? trials[i].Finish() : hold::Result{};
            }
            finished = elapsed>=hold::End;
        } else if (!guided) {
            if (source.player != pick || source.style != style || (reset && !source.started)) {
                source.Select(pick, style);
                meter.Reset();
            }
            source.Read(&meter,now);
            if (reset) meter.Reset();
            if (pick < 0) notice = "Waiting for a controller";
            else if (!source.started) notice = "Sensor unavailable. Press both shoulders to retry.";
            else if (!meter.count || now-source.last_time > 500) {
                notice = "Waiting for motion data. Check motion support and settings.";
                meter.Reset();
            }
        }

        u32 stride;
        auto *pixels = static_cast<uint32_t*>(framebufferBegin(&fb, &stride));
        tilt::View view{pixels, stride / 4, font};
        if (guided) view.Guided(elapsed,source.label,sources[1].label,results);
        else view.Draw(meter, source.label, notice);
        framebufferEnd(&fb);
    }

    for (auto &s : sources) s.Stop();
    framebufferClose(&fb);
    return 0;
}
