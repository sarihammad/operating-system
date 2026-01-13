#pragma once

namespace k {
using u8 = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;
using u64 = unsigned long long;
using usize = unsigned long long;

static_assert(sizeof(u8) == 1, "u8 size");
static_assert(sizeof(u16) == 2, "u16 size");
static_assert(sizeof(u32) == 4, "u32 size");
static_assert(sizeof(u64) == 8, "u64 size");
} // namespace k
