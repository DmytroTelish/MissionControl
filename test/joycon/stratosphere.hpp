// SPDX-License-Identifier: GPL-2.0-only
// Minimal host types and deterministic clock for the report tests.
#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <numbers>
#include <numeric>
#include <utility>
#include <limits>
#include <cstdlib>
#define BIT(i) (1U << (i))
#define ALWAYS_INLINE inline
#define PACKED __attribute__((packed))
#define AMS_UNREACHABLE_DEFAULT_CASE() default: std::abort()
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
using s8=int8_t; using s16=int16_t; using s32=int32_t; using s64=int64_t;
using Result=int;
namespace ams::os {
using Tick = s64;
inline Tick now = 12345000000000;
inline Tick GetSystemTick(){return now;}
struct Time {Tick value; Tick GetNanoSeconds() const{return value;} Tick GetMilliSeconds() const{return value/1000000;}};
inline Time ConvertToTimeSpan(Tick t){return {t};}
}
