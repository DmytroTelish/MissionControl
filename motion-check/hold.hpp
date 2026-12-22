// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace hold {
    constexpr unsigned Settle = 2000, Tilt = 3000, Hold = 5000, End = 7000;
    constexpr float Rad = std::numbers::pi_v<float> / 180;
    using Vector = std::array<float,3>;
    using Matrix = std::array<float,9>;

    struct Frame {
        unsigned ms;
        uint64_t ns;
        Vector acceleration, velocity;
        Matrix direction;
    };

    struct Result {
        bool ready = false;
        unsigned hz = 0, missed = 0, max_wait = 0;
        float gravity = -1, orientation = -1, gyro = -1, still = -1;
        float hold_gravity = -1, hold_orientation = -1, past = -1;
        int axis = 0, sign = 1, half_ms = -1;
    };

    template<size_t N>
    float Length(const std::array<float,N> &v) {
        float sum = 0;
        for (float x : v) sum += x*x;
        return std::sqrt(sum);
    }

    template<size_t N>
    void AddScaled(std::array<float,N> &a, const std::array<float,N> &b, float scale) {
        for (size_t i=0; i<N; ++i) a[i] += b[i]*scale;
    }

    // Chord length on the unit sphere, or Frobenius distance between
    // rotation matrices. Both work regardless of the starting grip.
    template<size_t N>
    float Turn(std::array<float,N> a, const std::array<float,N> &b) {
        AddScaled(a,b,-1);
        const float diameter = N==3 ? 2.f : std::sqrt(8.f);
        return 2*std::asin(std::min(1.f,Length(a)/diameter))/Rad;
    }

    struct Pose {
        Vector gravity{};
        Matrix direction{};
        unsigned count = 0;
        void Add(const Frame &f) {
            AddScaled(gravity,f.acceleration,1);
            AddScaled(direction,f.direction,1);
            ++count;
        }
        bool Finish() {
            const float n = Length(gravity);
            if (count<10 || !(n>0.8f*count)) return false;
            for (auto &x : gravity) x/=n;
            for (auto &x : direction) x/=count;
            return true;
        }
    };

    struct Range {
        float lo = 180, hi = 0;
        void Add(float n) { lo=std::min(n,lo); hi=std::max(n,hi); }
    };

    // At 200 Hz the measurement uses 1000 frames per controller. The first
    // two seconds give the player time to release the button and get ready.
    struct Trial {
        std::array<Frame,4096> frames;
        unsigned count = 0, missed = 0, max_wait = 0;
        uint64_t last_number = 0;
        bool overflow = false;

        void Reset() {
            count = missed = max_wait = 0;
            last_number = 0;
            overflow = false;
        }

        void Add(Frame f, uint64_t number) {
            if (f.ms<Settle || f.ms>=End || (count && number<=last_number)) return;
            if (count==frames.size()) { overflow=true; return; }
            const float length=Length(f.acceleration);
            if (!(length>0.01f) || !std::isfinite(length)) return;
            for (auto &v : f.acceleration) v/=length;
            if (count) {
                max_wait = std::max(max_wait, f.ms-frames[count-1].ms);
                missed += unsigned(std::min<uint64_t>(number-last_number-1, 99999));
            }
            frames[count++] = f;
            last_number = number;
        }

        Result Finish() const {
            Result r;
            if (overflow || count<2 || frames[0].ms>Settle+150 || frames[count-1].ms<End-150) return r;
            r.hz = (count*1000+(End-Settle)/2)/(End-Settle);
            r.missed = missed;
            r.max_wait = max_wait;
            Pose initial, final;
            Vector integral{};
            float sq_speed=0, seconds=0;
            bool timing=true, valid_direction=true, valid_rate=true;
            for (unsigned i=0; i<count; ++i) {
                const auto &f=frames[i];
                if (f.ms<Tilt) initial.Add(f);
                if (f.ms>=End-1000) final.Add(f);
                const float norm=Length(f.direction);
                if (!(norm>1.68f && norm<1.78f)) valid_direction=false;
                const float speed=Length(f.velocity)*360;
                if (!std::isfinite(speed)) valid_rate=false;
                if (f.ms<Tilt) sq_speed+=speed*speed;
                // Integrate fresh sensor samples, never the video frame interval.
                if (!f.ns || f.ns>100000000) timing=false;
                float dt=float(f.ns)*1e-9f;
                seconds+=dt;
                if (f.ms>=Tilt) AddScaled(integral,f.velocity,360*dt);
            }
            if (!initial.Finish() || !final.Finish()) return r;
            r.ready=true;
            r.gravity=Turn(initial.gravity,final.gravity);
            if (valid_rate) r.still=std::sqrt(sq_speed/initial.count);
            if (valid_rate && timing && !missed && std::abs(seconds-(End-Settle)*0.001f)<0.5f) {
                r.gyro=Length(integral);
                for (int i=1; i<3; ++i)
                    if (std::abs(integral[i])>std::abs(integral[r.axis])) r.axis=i;
                r.sign=integral[r.axis]<0 ? -1 : 1;
            }
            if (valid_direction) r.orientation=Turn(initial.direction,final.direction);
            Range gravity, orientation;
            float peak=0;
            for (unsigned i=0; i<count; ++i) {
                const auto &f=frames[i];
                if (f.ms<Tilt) continue;
                if (f.ms>=End-1000) gravity.Add(Turn(initial.gravity,f.acceleration));
                if (!valid_direction) continue;
                float angle=Turn(initial.direction,f.direction);
                peak=std::max(peak,angle);
                if (f.ms>=End-1000) orientation.Add(angle);
                if (r.orientation>=8 && !missed && max_wait<=100 && r.half_ms<0 && angle>=r.orientation/2)
                    r.half_ms=int(f.ms-Tilt);
            }
            r.hold_gravity=gravity.hi-gravity.lo;
            if (valid_direction) {
                r.hold_orientation=orientation.hi-orientation.lo;
                r.past=std::max(0.f,peak-r.orientation);
            }
            return r;
        }
    };
}
