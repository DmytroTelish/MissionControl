// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "tilt.hpp"
#include <cstdio>

namespace tilt {
    using Color = uint32_t;
    constexpr Color Rgb(unsigned rgb) {
        return 0xff000000 | ((rgb & 255) << 16) | (rgb & 0xff00) | (rgb >> 16);
    }
    constexpr Color Navy = Rgb(0x091423), Panel = Rgb(0x122338), Grid = Rgb(0x2c4157);
    constexpr Color White = Rgb(0xf1f5fa), Muted = Rgb(0xa8bed3), Mint = Rgb(0x60f2bc);
    constexpr Color AxisX = Rgb(0x67cfff), AxisY = Rgb(0xffbc67);

    struct View {
        Color *pixels;
        unsigned stride;
        const uint16_t *font;

        void Box(int x, int y, int w, int h, Color color) {
            const int l = std::max(x, 0), r = std::min(x + w, 1280);
            if (l >= r) return;
            for (int i = std::max(0, y); i < std::min(y + h, 720); ++i)
                std::fill(pixels + i*stride + l, pixels + i*stride + r, color);
        }

        void Text(int x, int y, const char *s, Color color, int scale = 1) {
            for (; *s; ++s, x += 16*scale) {
                const auto glyph = font + 16*static_cast<unsigned char>(*s);
                for (int j = 0; j < 16; ++j)
                    for (int i = 0; i < 16; ++i)
                        if (glyph[j] & (0x8000 >> i))
                            Box(x+i*scale, y+j*scale, scale, scale, color);
            }
        }

        void Line(int x, int y, int x2, int y2, Color color) {
            int n = std::max(std::abs(x2-x), std::abs(y2-y));
            if (!n) return;
            for (int i = 0; i <= n; ++i)
                Box(x+(x2-x)*i/n-1, y+(y2-y)*i/n-1, 3, 3, color);
        }

        void Axis(int y, const char *label, Color color, float angle, float peak) {
            char msg[48];
            Box(880, y, 352, 154, Panel);
            Box(880, y, 5, 154, color);
            Text(906, y+20, label, color);
            const bool onTarget = std::abs(std::abs(angle)-Target) <= Tolerance;
            if (onTarget) Text(1060, y+20, "ON TARGET", Mint);
            std::snprintf(msg, sizeof(msg), "%+.1f", angle);
            Text(904, y+55, msg, White, 2);
            Text(1148, y+69, "deg", Muted);
            std::snprintf(msg, sizeof(msg), "Peak %.1f", peak);
            Text(904, y+112, msg, Muted);
            std::snprintf(msg, sizeof(msg), "+%.1f", std::max(0.f, peak - Target));
            Text(1114, y+112, msg, peak > Target + Tolerance ? AxisY : Muted);
        }

        void Draw(const Meter &meter, const char *source, const char *notice) {
            Box(0, 0, 1280, 720, Navy);
            Line(48, 60, 61, 60, Mint);
            Line(61, 60, 70, 36, Mint);
            Line(70, 36, 81, 76, Mint);
            Line(81, 76, 90, 52, Mint);
            Line(90, 52, 104, 52, Mint);
            Text(126, 42, "Motion Check", White, 2);
            Text(908, 50, source, Muted);
            Box(48, 100, 1184, 2, Grid);
            if (notice) {
                Text(72, 285, notice, AxisY);
                Text(72, 334, "Connect one single Joy-Con or Pro Controller.", White);
                Text(72, 370, "In Change Grip/Order, press SL + SR for a single Joy-Con.", Muted);
            } else {
                Text(48, 130, "Tilt slowly to either 15 deg line. Hold still, then return.", White);
                Box(48, 178, 808, 388, Panel);
                Text(76, 204, "TILT / DEGREES", Muted);
                Text(636, 204, "LAST 4 SEC", Muted);
                for (int i = -2; i <= 2; ++i) {
                    const int y = 385 - 67*i;
                    const bool target = std::abs(i)==1;
                    if (target) Box(151, y-4, 674, 9, Rgb(0x1c4947));
                    Box(151, y, 674, i == 0 ? 2 : 1, target ? Mint : Grid);
                    char label[12];
                    std::snprintf(label, sizeof(label), "%3d", i*15);
                    Text(75, y-7, label, target ? Mint : Muted);
                }
                for (int i=0; i<4; ++i) Box(151+i*168, 251, 1, 269, Grid);
                const auto latest = meter.Recent();
                auto row = [](float v){return 385 - int(std::round(std::clamp(v,-30.f,30.f)*67/15));};
                int x = 824;
                auto prev = latest;
                for (unsigned i=1; i<meter.count; ++i) {
                    const auto &p = meter.Recent(i);
                    if (latest.ms-p.ms > 4000) break;
                    const int px = 824-int((latest.ms-p.ms)*672/4000);
                    Line(x,row(prev.x),px,row(p.x),AxisX);
                    Line(x,row(prev.y),px,row(p.y),AxisY);
                    x = px;
                    prev = p;
                }
                Box(820, row(latest.x)-4, 9, 9, AxisX);
                Box(820, row(latest.y)-4, 9, 9, AxisY);
                Axis(178, "X AXIS", AxisX, latest.x, meter.peak_x);
                Axis(348, "Y AXIS", AxisY, latest.y, meter.peak_y);
                char range[48];
                std::snprintf(range, sizeof(range), "0.5s range  %.1f deg", meter.Spread());
                Text(880, 534, range, Muted);
                Text(48, 596, "Peak = max tilt since reset.  + = degrees past the target.", Muted);
            }
            Box(48, 640, 1184, 2, Grid);
            Text(48, 669, "SL + SR or L + R", Mint);
            Text(328, 669, "Recenter when level", White);
            Text(970, 669, "+ or -", Mint);
            Text(1100, 669, "Exit", White);
        }
    };
}
