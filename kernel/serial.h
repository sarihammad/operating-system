#pragma once

#include "kernel/types.h"

namespace kernel::serial {
// severity levels for structured logging.
enum class Level : k::u8 {
  kDebug = 0,
  kInfo = 1,
  kWarn = 2,
  kError = 3,
};

// initialize the serial port.
void init();

// write a single character to the serial port.
void write_char(char c);

// write a null-terminated string to the serial port.
void write(const char* s);

// minimal formatted output: %% %c %s %d %u %x %p.
void writef(const char* fmt, ...);

// log a message with a level prefix and newline.
void log(Level level, const char* msg);

// formatted logging with level prefix and newline.
void logf(Level level, const char* fmt, ...);

// copy the ring buffer into out and return bytes written.
k::usize snapshot(char* out, k::usize max_len);

// return the number of bytes currently stored in the ring buffer.
k::usize buffered_len();

// return the ring buffer capacity.
k::usize buffer_capacity();
} // namespace kernel::serial
