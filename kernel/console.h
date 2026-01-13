#pragma once

#include "kernel/framebuffer.h"
#include "kernel/types.h"

namespace kernel::console {
// initialize the console from a framebuffer provided by the boot loader.
void init(const FramebufferInfo* fb);

// clear the console and reset the cursor.
void clear();

// set the text cursor in character cells.
void set_cursor(k::u32 col, k::u32 row);

// write a single character to the console.
void write_char(char c);

// write a null-terminated string to the console.
void write(const char* s);

// write an unsigned integer in decimal.
void write_dec(k::u64 value);

// write a signed integer in decimal.
void write_int(long long value);

// write an unsigned integer in hexadecimal.
void write_hex(k::u64 value, bool prefix = true);

// minimal formatted output: %% %c %s %d %u %x %p.
void writef(const char* fmt, ...);
} // namespace kernel::console
