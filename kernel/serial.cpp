#include "kernel/serial.h"

#include <stdarg.h>

#include "arch/x86_64/port_io.h"

namespace {
constexpr k::u16 kCom1 = 0x3F8;
constexpr k::usize kRingCapacity = 4096;

// ring buffer state for keeping recent logs.
char g_ring[kRingCapacity]{};
k::usize g_head = 0;
k::usize g_count = 0;
bool g_ready = false;

// return true when the uart is ready to transmit.
bool tx_ready() {
  return (arch::x86_64::inb(kCom1 + 5) & 0x20) != 0;
}

// push a byte into the ring buffer, overwriting the oldest data on overflow.
void ring_push(char c) {
  g_ring[g_head] = c;
  g_head = (g_head + 1) % kRingCapacity;
  if (g_count < kRingCapacity) {
    ++g_count;
  }
}

// compute the index of the oldest byte in the ring.
k::usize ring_start() {
  return (g_head + kRingCapacity - g_count) % kRingCapacity;
}

// send a character to the hardware without touching the ring buffer.
void send_char(char c) {
  while (!tx_ready()) {
    asm volatile("pause");
  }
  arch::x86_64::outb(kCom1, static_cast<k::u8>(c));
}

// copy the ring buffer contents into out in chronological order.
k::usize ring_snapshot(char* out, k::usize max_len) {
  if (!out || max_len == 0) {
    return 0;
  }
  const k::usize to_copy = g_count < max_len ? g_count : max_len;
  k::usize idx = ring_start();
  for (k::usize i = 0; i < to_copy; ++i) {
    out[i] = g_ring[idx];
    idx = (idx + 1) % kRingCapacity;
  }
  return to_copy;
}

// write a number in decimal into the serial stream.
void write_dec_impl(k::u64 value) {
  char buf[32];
  k::u32 len = 0;
  do {
    buf[len++] = static_cast<char>('0' + (value % 10));
    value /= 10;
  } while (value != 0);
  while (len > 0) {
    kernel::serial::write_char(buf[--len]);
  }
}

// write a number in hexadecimal into the serial stream.
void write_hex_impl(k::u64 value, bool prefix, k::u32 width) {
  static constexpr char kHexDigits[] = "0123456789abcdef";
  char buf[32];
  k::u32 len = 0;
  do {
    buf[len++] = kHexDigits[value & 0xF];
    value >>= 4;
  } while (value != 0);
  while (len < width) {
    buf[len++] = '0';
  }
  if (prefix) {
    kernel::serial::write("0x");
  }
  while (len > 0) {
    kernel::serial::write_char(buf[--len]);
  }
}

// map a log level to a label string.
const char* level_label(kernel::serial::Level level) {
  switch (level) {
    case kernel::serial::Level::kDebug:
      return "debug";
    case kernel::serial::Level::kInfo:
      return "info";
    case kernel::serial::Level::kWarn:
      return "warn";
    case kernel::serial::Level::kError:
      return "error";
  }
  return "unknown";
}
} // namespace

namespace kernel::serial {
void init() {
  arch::x86_64::outb(kCom1 + 1, 0x00); // disable interrupts.
  arch::x86_64::outb(kCom1 + 3, 0x80); // enable dlab.
  arch::x86_64::outb(kCom1 + 0, 0x01); // divisor low: 115200 baud.
  arch::x86_64::outb(kCom1 + 1, 0x00); // divisor high.
  arch::x86_64::outb(kCom1 + 3, 0x03); // 8 bits, no parity, one stop bit.
  arch::x86_64::outb(kCom1 + 2, 0xC7); // enable fifo, clear, 14-byte threshold.
  arch::x86_64::outb(kCom1 + 4, 0x0B); // irqs enabled, rts/dsr set.
  g_ready = true;
  // flush the ring buffer so early logs reach the host.
  const k::usize start = ring_start();
  for (k::usize i = 0, idx = start; i < g_count; ++i) {
    send_char(g_ring[idx]);
    idx = (idx + 1) % kRingCapacity;
  }
}

void write_char(char c) {
  ring_push(c);
  if (!g_ready) {
    return;
  }
  send_char(c);
}

void write(const char* s) {
  for (; s && *s; ++s) {
    if (*s == '\n') {
      write_char('\r');
    }
    write_char(*s);
  }
}

void writef(const char* fmt, ...) {
  if (!fmt) {
    return;
  }
  va_list args;
  va_start(args, fmt);
  for (; *fmt; ++fmt) {
    if (*fmt != '%') {
      write_char(*fmt);
      continue;
    }
    ++fmt;
    if (*fmt == '%') {
      write_char('%');
      continue;
    }
    bool long_mod = false;
    bool long_long_mod = false;
    if (*fmt == 'l') {
      long_mod = true;
      if (*(fmt + 1) == 'l') {
        long_long_mod = true;
        ++fmt;
      }
      ++fmt;
    }
    switch (*fmt) {
      case 'c': {
        const int value = va_arg(args, int);
        write_char(static_cast<char>(value));
        break;
      }
      case 's': {
        const char* value = va_arg(args, const char*);
        write(value ? value : "(null)");
        break;
      }
      case 'd': {
        if (long_mod || long_long_mod) {
          const long long value = va_arg(args, long long);
          if (value < 0) {
            write_char('-');
            const k::u64 magnitude =
                static_cast<k::u64>(-(value + 1)) + 1;
            write_dec_impl(magnitude);
          } else {
            write_dec_impl(static_cast<k::u64>(value));
          }
        } else {
          const int value = va_arg(args, int);
          if (value < 0) {
            write_char('-');
            write_dec_impl(static_cast<k::u64>(-(value + 1)) + 1);
          } else {
            write_dec_impl(static_cast<k::u64>(value));
          }
        }
        break;
      }
      case 'u': {
        if (long_mod || long_long_mod) {
          const unsigned long long value = va_arg(args, unsigned long long);
          write_dec_impl(static_cast<k::u64>(value));
        } else {
          const unsigned int value = va_arg(args, unsigned int);
          write_dec_impl(static_cast<k::u64>(value));
        }
        break;
      }
      case 'x': {
        if (long_mod || long_long_mod) {
          const unsigned long long value = va_arg(args, unsigned long long);
          write_hex_impl(static_cast<k::u64>(value), false, 0);
        } else {
          const unsigned int value = va_arg(args, unsigned int);
          write_hex_impl(static_cast<k::u64>(value), false, 0);
        }
        break;
      }
      case 'p': {
        const void* value = va_arg(args, void*);
        const k::u32 width = static_cast<k::u32>(sizeof(void*) * 2);
        write_hex_impl(reinterpret_cast<k::u64>(value), true, width);
        break;
      }
      default:
        write_char('%');
        if (*fmt) {
          write_char(*fmt);
        }
        break;
    }
  }
  va_end(args);
}

void log(Level level, const char* msg) {
  write("[");
  write(level_label(level));
  write("] ");
  write(msg ? msg : "(null)");
  write("\n");
}

void logf(Level level, const char* fmt, ...) {
  write("[");
  write(level_label(level));
  write("] ");
  if (!fmt) {
    write("(null)\n");
    return;
  }
  va_list args;
  va_start(args, fmt);
  // reuse writef logic by routing through a local formatter.
  for (; *fmt; ++fmt) {
    if (*fmt != '%') {
      write_char(*fmt);
      continue;
    }
    ++fmt;
    if (*fmt == '%') {
      write_char('%');
      continue;
    }
    bool long_mod = false;
    bool long_long_mod = false;
    if (*fmt == 'l') {
      long_mod = true;
      if (*(fmt + 1) == 'l') {
        long_long_mod = true;
        ++fmt;
      }
      ++fmt;
    }
    switch (*fmt) {
      case 'c': {
        const int value = va_arg(args, int);
        write_char(static_cast<char>(value));
        break;
      }
      case 's': {
        const char* value = va_arg(args, const char*);
        write(value ? value : "(null)");
        break;
      }
      case 'd': {
        if (long_mod || long_long_mod) {
          const long long value = va_arg(args, long long);
          if (value < 0) {
            write_char('-');
            const k::u64 magnitude =
                static_cast<k::u64>(-(value + 1)) + 1;
            write_dec_impl(magnitude);
          } else {
            write_dec_impl(static_cast<k::u64>(value));
          }
        } else {
          const int value = va_arg(args, int);
          if (value < 0) {
            write_char('-');
            write_dec_impl(static_cast<k::u64>(-(value + 1)) + 1);
          } else {
            write_dec_impl(static_cast<k::u64>(value));
          }
        }
        break;
      }
      case 'u': {
        if (long_mod || long_long_mod) {
          const unsigned long long value = va_arg(args, unsigned long long);
          write_dec_impl(static_cast<k::u64>(value));
        } else {
          const unsigned int value = va_arg(args, unsigned int);
          write_dec_impl(static_cast<k::u64>(value));
        }
        break;
      }
      case 'x': {
        if (long_mod || long_long_mod) {
          const unsigned long long value = va_arg(args, unsigned long long);
          write_hex_impl(static_cast<k::u64>(value), false, 0);
        } else {
          const unsigned int value = va_arg(args, unsigned int);
          write_hex_impl(static_cast<k::u64>(value), false, 0);
        }
        break;
      }
      case 'p': {
        const void* value = va_arg(args, void*);
        const k::u32 width = static_cast<k::u32>(sizeof(void*) * 2);
        write_hex_impl(reinterpret_cast<k::u64>(value), true, width);
        break;
      }
      default:
        write_char('%');
        if (*fmt) {
          write_char(*fmt);
        }
        break;
    }
  }
  va_end(args);
  write("\n");
}

k::usize snapshot(char* out, k::usize max_len) {
  return ring_snapshot(out, max_len);
}

k::usize buffered_len() {
  return g_count;
}

k::usize buffer_capacity() {
  return kRingCapacity;
}
} // namespace kernel::serial
