#pragma once

#include "kernel/framebuffer.h"
#include "kernel/types.h"

namespace kernel {
// high-level memory region types for the physical allocator.
enum class MemoryRegionType : k::u32 {
  kUsable = 0,
  kReserved = 1,
  kAcpiReclaimable = 2,
  kAcpiNvs = 3,
  kMmio = 4,
  kMmioPorts = 5,
  kBadMemory = 6,
  kUnknown = 7,
};

// a single region from the firmware memory map.
struct MemoryRegion {
  k::u64 base;
  k::u64 length;
  MemoryRegionType type;
};

// collection of memory regions passed to the kernel.
struct MemoryMap {
  MemoryRegion* regions;
  k::u32 region_count;
};

// boot-time info passed into the kernel entry.
struct BootInfo {
  FramebufferInfo framebuffer;
  MemoryMap memory_map;
};
} // namespace kernel
