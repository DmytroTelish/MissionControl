// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "tilt.hpp"
#include "hold.hpp"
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

        void Header(const char *source) {
            Box(0, 0, 1280, 720, Navy);
            Line(48, 60, 61, 60, Mint);
            Line(61, 60, 70, 36, Mint);
            Line(70, 36, 81, 76, Mint);
            Line(81, 76, 90, 52, Mint);
            Line(90, 52, 104, 52, Mint);
            Text(126, 42, "Motion Check", White, 2);
            Text(908, 50, source, Muted);
            Box(48, 100, 1184, 2, Grid);
        }

        void Column(int x, const char *label, const hold::Result &r, Color color) {
            char msg[48];
            Box(x-20,124,362,438,Panel);
            Box(x-20,124,362,4,color);
            Text(x,146,label,color);
            if (!r.ready) {
                Text(x,218,"Incomplete data",AxisY);
                Text(x,264,"Check connection",Muted);
                Text(x,294,"and try again.",Muted);
                return;
            }
            auto value = [&](int row, float n, const char *unit) {
                std::snprintf(msg,sizeof(msg),"%.1f %s",n,unit);
                Text(x,190+row*37,n>=0 ? msg : "--",White);
            };
            value(0,r.gravity,"deg");
            value(1,r.gyro,"deg");
            if (r.gyro>=1) {
                std::snprintf(msg,sizeof(msg),"%c%c",r.sign>0 ? '+' : '-',"XYZ"[r.axis]);
                Text(x+242,227,msg,color);
            }
            value(2,r.orientation,"deg");
            std::snprintf(msg,sizeof(msg),"%d ms",r.half_ms);
            Text(x,301,r.half_ms>=0 ? msg : "--",White);
            value(4,r.past,"deg");
            value(5,r.hold_orientation,"deg");
            value(6,r.hold_gravity,"deg");
            value(7,r.still,"deg/s");
            std::snprintf(msg,sizeof(msg),"%u Hz / %u",r.hz,r.missed);
            Text(x,486,msg,r.missed ? AxisY : White);
            std::snprintf(msg,sizeof(msg),"%u ms",r.max_wait);
            Text(x,523,msg,White);
        }

        void Guided(unsigned ms, const char *first, const char *second, const hold::Result *results) {
            const bool pair = *second;
            const bool done = ms>=hold::End;
            Header(done ? "TILT + HOLD / RESULT" : "TILT + HOLD");
            if (!done) {
                Text(48,143,first,AxisX);
                if (pair) Text(480,143,second,AxisY);
                const bool before=ms<hold::Tilt, moving=ms>=hold::Tilt && ms<hold::Hold;
                const auto color = moving ? Mint : AxisX;
                const unsigned end = before ? hold::Tilt : moving ? hold::Hold : hold::End;
                Text(48,251,before ? "Get still" : moving ? "Tilt toward you" : "Hold that angle",color,3);
                char msg[20];
                std::snprintf(msg,sizeof(msg),"%.1f s",(end-ms)/1000.f);
                Text(1040,259,msg,White,2);
                Text(48,349,before ? "Start in your playing grip. Keep still until the tilt cue." :
                     moving ? "Tilt about 20 degrees in one smooth motion, then stop." :
                              "Stay still. Your results will freeze on screen.",White);
                Box(48,429,1184,12,Grid);
                Box(48,429,1184*ms/hold::End,12,Mint);
                for (unsigned t : {hold::Tilt,hold::Hold}) Box(48+1184*t/hold::End,421,3,28,White);
                Text(48,473,"1  STILL",before ? White : Muted);
                Text(564,473,"2  TILT",moving ? White : Muted);
                Text(902,473,"3  HOLD",ms>=hold::Hold ? White : Muted);
                Text(48,585,pair ? "Move both together. Keep their positions fixed relative to each other." :
                                    "For a comparison, connect two players and move them together.",Muted);
            } else {
                static constexpr const char *rows[] = {
                    "Gravity tilt", "Gyro turn", "Switch turn", "Halfway after cue",
                    "Past final angle", "Hold range / Switch", "Hold range / gravity",
                    "Gyro at start", "Samples / missed", "Longest read gap"
                };
                Text(48,146,"TILT AND HOLD",Mint);
                for (int i=0; i<10; ++i) Text(48,190+i*37,rows[i],i<3 ? White : Muted);
                Column(504,first,results[0],AxisX);
                if (pair) Column(890,second,results[1],AxisY);
                else {
                    Text(890,146,"COMPARE",Mint);
                    Text(890,194,"Connect a second",White);
                    Text(890,224,"player and repeat",White);
                    Text(890,254,"with both moving",White);
                    Text(890,284,"together.",White);
                    Text(890,392,"--  unavailable",Muted);
                }
                Text(48,592,"Halfway includes your reaction time. Compare only simultaneous tilts.",Muted);
            }
            Box(48,640,1184,2,Grid);
            Text(48,669,"SL + SR or L + R",Mint);
            Text(328,669,"Live graph",White);
            if (done) {
                Text(585,669,"Face button",Mint);
                Text(784,669,"Retry",White);
            }
            Text(970,669,"+ or -",Mint);
            Text(1100,669,"Exit",White);
        }

        void Draw(const Meter &meter, const char *source, const char *notice) {
            Header(source);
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
                Text(48, 596, "Face button", Mint);
                Text(250, 596, "Start a 7-second tilt and hold test for 1 or 2 players.", White);
            }
            Box(48, 640, 1184, 2, Grid);
            Text(48, 669, "SL + SR or L + R", Mint);
            Text(328, 669, "Recenter when level", White);
            Text(970, 669, "+ or -", Mint);
            Text(1100, 669, "Exit", White);
        }
    };
}
