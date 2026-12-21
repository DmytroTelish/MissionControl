// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Read the console's accelerometer, independently of the emulation code.
// A slow tilt moves gravity between axes. Translation also affects this test.
namespace tilt {
    constexpr float Target = 15.0f;
    constexpr float Tolerance = 1.0f;
    constexpr unsigned History = 1024;
    constexpr unsigned WindowMs = 500;

    struct Sample {
        float x, y;
        uint64_t ms;
    };

    struct Meter {
        Sample history[History]{};
        unsigned count = 0, next = 0;
        float peak_x = 0, peak_y = 0;
        float zero_x = 0, zero_y = 0;
        bool centered = false;

        void Reset() {
            count = next = 0;
            peak_x = peak_y = 0;
            centered = false;
        }

        bool Push(float x, float y, float z, uint64_t ms) {
            const float length = std::sqrt(x*x + y*y + z*z);
            if (!(length > 0.01f) || !std::isfinite(length)) return false;
            const float a = std::asin(std::clamp(x / length, -1.0f, 1.0f)) * 57.29578f;
            const float b = std::asin(std::clamp(y / length, -1.0f, 1.0f)) * 57.29578f;
            if (!centered) {
                zero_x = a;
                zero_y = b;
                centered = true;
            }
            const Sample sample{a - zero_x, b - zero_y, ms};
            history[next] = sample;
            next = (next + 1) % History;
            count = std::min(count + 1, History);
            peak_x = std::max(peak_x, std::abs(sample.x));
            peak_y = std::max(peak_y, std::abs(sample.y));
            return true;
        }

        const Sample& Recent(unsigned index = 0) const {
            return history[(next + History - index - 1) % History];
        }

        // Largest peak-to-peak change on either axis in the last half second.
        float Spread() const {
            if (!count) return 0;
            const auto latest = Recent();
            float xmin = latest.x, xmax = latest.x, ymin = latest.y, ymax = latest.y;
            for (unsigned i = 1; i < count; ++i) {
                const auto &p = Recent(i);
                if (latest.ms - p.ms > WindowMs) break;
                xmin = std::min(xmin, p.x);
                xmax = std::max(xmax, p.x);
                ymin = std::min(ymin, p.y);
                ymax = std::max(ymax, p.y);
            }
            return std::max(xmax - xmin, ymax - ymin);
        }
    };
}
