#pragma once

#include "kernel/types.h"

namespace kernel {
enum class PixelFormat : k::u32 {
  kBgr = 0,
  kRgb = 1,
  kUnknown = 2,
};

struct FramebufferInfo {
  void* base;
  k::u32 width;
  k::u32 height;
  k::u32 pixels_per_scanline;
  PixelFormat format;
};
} // namespace kernel
