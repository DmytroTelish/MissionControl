// SPDX-License-Identifier: GPL-2.0-only
#include "../../motion-check/hold.hpp"
#include <cassert>

using namespace hold;

static Trial trial;

Frame Sample(unsigned ms, float gravity, float orientation, float speed) {
    const float a = gravity * Rad, b = orientation * Rad;
    const float s = std::sin(b), c = std::cos(b);
    return {ms, 5000000, {0, std::sin(a), std::cos(a)}, {speed / 360, 0, 0},
            {1,0,0, 0,c,-s, 0,s,c}};
}

// The start pose is deliberately steep. Cross vertical during the test.
Result Run(int sign, int lag, bool skip = false, bool no_clock = false, bool no_direction = false) {
    trial.Reset();
    for (unsigned t=0; t<End; t+=5) {
        if (skip && t >= Tilt+500 && t < Tilt+600) continue;
        int elapsed = int(t)-int(Tilt)-lag;
        float turn = std::clamp(elapsed/1000.f, 0.f, 1.f)*20*sign;
        float rate = elapsed>0 && elapsed<=1000 ? 16*sign : 0;
        float peak = elapsed>=1100 && elapsed<1200 ? 3*sign : 0;
        float shake = (t>=End-1000 ? (t%10 ? 0.5f : -0.5f) : 0);
        Frame f=Sample(t, 82+turn+shake, 55+turn+peak, rate);
        if (no_clock) f.ns = 0;
        if (no_direction) f.direction = {};
        trial.Add(f, t/5+1);
    }
    return trial.Finish();
}

int main() {
    for (int sign : {1,-1}) {
        auto r=Run(sign, 0);
        assert(r.ready && !r.missed && r.hz==200 && r.max_wait==5);
        assert(std::abs(r.gravity-20)<0.05 && std::abs(r.orientation-20)<0.05);
        assert(std::abs(r.half_ms-500)<10 && std::abs(r.past-3)<0.05);
        assert(std::abs(r.hold_gravity-1)<0.05 && r.hold_orientation<0.05);
        assert(std::abs(r.gyro-16)<0.05 && r.axis==0 && r.sign==sign && r.still<0.01);
        auto delayed=Run(sign, 120);
        assert(std::abs(delayed.half_ms - r.half_ms - 120)<10);
    }
    auto gap=Run(1, 0, true);
    assert(gap.missed==20 && gap.max_wait==105 && gap.gyro<0 && gap.half_ms<0);
    auto no_clock=Run(1,0,false,true);
    assert(no_clock.ready && no_clock.gyro<0 && no_clock.orientation>19);
    auto no_dir=Run(1,0,false,false,true);
    assert(no_dir.ready && no_dir.orientation<0 && no_dir.half_ms<0 && no_dir.gravity>19);
    trial.Reset();
    assert(!trial.Finish().ready);
    for(unsigned i=0; i<End; i+=5) {
        auto frame=Sample(i,90,0,0);
        trial.Add(frame,i/5+1);
        trial.Add(frame,i/5+1); // A repeated read must not double-count.
    }
    auto still=trial.Finish();
    assert(still.ready && still.hz==200 && still.half_ms<0 && still.gyro==0);
    assert(still.gravity<0.01 && still.orientation<0.01);
    trial.Reset();
    for(unsigned i=0; i<End-1200; i+=5) trial.Add(Sample(i,0,0,0),i+1);
    assert(!trial.Finish().ready);
}
