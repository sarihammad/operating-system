#include "kernel/memory.h"

namespace {
constexpr k::u64 kInvalidAddr = ~static_cast<k::u64>(0);

// allocator state.
k::u8* g_bitmap = nullptr;
k::u64 g_total_pages = 0;
k::u64 g_used_pages = 0;
k::u64 g_bitmap_bytes = 0;
k::u64 g_bitmap_phys = kInvalidAddr;

// align value up to a power-of-two boundary.
k::u64 align_up(k::u64 value, k::u64 align) {
  return (value + align - 1) & ~(align - 1);
}

// test whether a page is marked as used.
bool bit_is_set(k::u64 index) {
  return (g_bitmap[index / 8] >> (index % 8)) & 0x1;
}

// mark a page as used.
void bit_set(k::u64 index) {
  g_bitmap[index / 8] |= static_cast<k::u8>(1u << (index % 8));
}

// mark a page as free.
void bit_clear(k::u64 index) {
  g_bitmap[index / 8] &= static_cast<k::u8>(~(1u << (index % 8)));
}

// mark a range of pages as free.
void mark_free(k::u64 start_page, k::u64 end_page) {
  for (k::u64 page = start_page; page < end_page; ++page) {
    if (bit_is_set(page)) {
      bit_clear(page);
      --g_used_pages;
    }
  }
}

// mark a range of pages as used.
void mark_used(k::u64 start_page, k::u64 end_page) {
  for (k::u64 page = start_page; page < end_page; ++page) {
    if (!bit_is_set(page)) {
      bit_set(page);
      ++g_used_pages;
    }
  }
}
} // namespace

namespace kernel::memory {
void init(const BootInfo* boot_info) {
  g_bitmap = nullptr;
  g_total_pages = 0;
  g_used_pages = 0;
  g_bitmap_bytes = 0;
  g_bitmap_phys = kInvalidAddr;
  if (!boot_info || !boot_info->memory_map.regions || boot_info->memory_map.region_count == 0) {
    return;
  }

  // find the highest usable address to size the bitmap.
  k::u64 max_phys = 0;
  for (k::u32 i = 0; i < boot_info->memory_map.region_count; ++i) {
    const MemoryRegion& region = boot_info->memory_map.regions[i];
    if (region.type != MemoryRegionType::kUsable) {
      continue;
    }
    const k::u64 region_end = region.base + region.length;
    if (region_end > max_phys) {
      max_phys = region_end;
    }
  }
  g_total_pages = align_up(max_phys, kPageSize) / kPageSize;
  g_bitmap_bytes = (g_total_pages + 7) / 8;
  if (g_total_pages == 0 || g_bitmap_bytes == 0) {
    return;
  }

  // place the bitmap in the first usable region with enough space.
  for (k::u32 i = 0; i < boot_info->memory_map.region_count; ++i) {
    const MemoryRegion& region = boot_info->memory_map.regions[i];
    if (region.type != MemoryRegionType::kUsable) {
      continue;
    }
    if (region.length >= g_bitmap_bytes) {
      g_bitmap_phys = region.base;
      break;
    }
  }
  if (g_bitmap_phys == kInvalidAddr) {
    return;
  }

  // assume an identity map so the bitmap can be written by the kernel.
  g_bitmap = reinterpret_cast<k::u8*>(g_bitmap_phys);

  // mark all pages used, then free usable regions.
  g_used_pages = g_total_pages;
  for (k::u64 i = 0; i < g_bitmap_bytes; ++i) {
    g_bitmap[i] = 0xFF;
  }

  for (k::u32 i = 0; i < boot_info->memory_map.region_count; ++i) {
    const MemoryRegion& region = boot_info->memory_map.regions[i];
    if (region.type != MemoryRegionType::kUsable) {
      continue;
    }
    const k::u64 start_page = region.base / kPageSize;
    const k::u64 end_page = align_up(region.base + region.length, kPageSize) / kPageSize;
    mark_free(start_page, end_page);
  }

  // reserve the pages that back the bitmap itself.
  const k::u64 bitmap_start_page = g_bitmap_phys / kPageSize;
  const k::u64 bitmap_end_page =
      align_up(g_bitmap_phys + g_bitmap_bytes, kPageSize) / kPageSize;
  mark_used(bitmap_start_page, bitmap_end_page);
}

void* alloc_page() {
  if (!g_bitmap || g_total_pages == 0) {
    return nullptr;
  }
  for (k::u64 page = 0; page < g_total_pages; ++page) {
    if (!bit_is_set(page)) {
      bit_set(page);
      ++g_used_pages;
      return reinterpret_cast<void*>(page * kPageSize);
    }
  }
  return nullptr;
}

void free_page(void* addr) {
  if (!g_bitmap || !addr) {
    return;
  }
  const k::u64 page = reinterpret_cast<k::u64>(addr) / kPageSize;
  if (page >= g_total_pages) {
    return;
  }
  if (bit_is_set(page)) {
    bit_clear(page);
    --g_used_pages;
  }
}

k::u64 total_pages() {
  return g_total_pages;
}

k::u64 used_pages() {
  return g_used_pages;
}
} // namespace kernel::memory
