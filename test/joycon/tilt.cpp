// SPDX-License-Identifier: GPL-2.0-only
#include "../../motion-check/tilt.hpp"
#include <cassert>

int main() {
    tilt::Meter m;
    assert(!m.Push(0,0,0,0));
    assert(!m.Push(NAN,1,1,0));
    assert(m.Push(0,0,-1,10));
    assert(m.Push(0.258819f,0,-0.965926f,250));
    assert(std::abs(m.Recent().x - 15) < 0.01f && m.peak_y == 0);
    assert(m.Push(0.309017f,0,-0.951057f,300));
    assert(std::abs(m.peak_x - 18) < 0.01f && m.Spread() > 17);
    for (int i=301; i<2400; ++i) m.Push(0.258819f,0,-0.965926f,i);
    assert(m.count == tilt::History && m.Spread() == 0);
    assert(std::abs(m.peak_x - tilt::Target - 3) < 0.01f);
    m.Reset();
    assert(!m.count && m.peak_x == 0 && !m.centered);
    m.Push(0,0.258819f,0.965926f,3000);
    m.Push(0,0,1,3100);
    assert(std::abs(m.Recent().y + 15) < 0.01f && m.peak_x == 0);
}
