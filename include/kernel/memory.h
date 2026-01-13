#pragma once

#include "kernel/boot_info.h"
#include "kernel/types.h"

namespace kernel::memory {
// page size used by the physical allocator.
constexpr k::u64 kPageSize = 4096;

// initialize the physical page allocator from boot info.
void init(const BootInfo* boot_info);

// allocate a single physical page, or nullptr on failure.
void* alloc_page();

// free a page previously returned by alloc_page.
void free_page(void* addr);

// report total and used page counts.
k::u64 total_pages();
k::u64 used_pages();
} // namespace kernel::memory
