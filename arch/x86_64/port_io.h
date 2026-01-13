#pragma once

#include "kernel/types.h"

namespace arch::x86_64 {
inline void outb(k::u16 port, k::u8 value) {
  asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

inline k::u8 inb(k::u16 port) {
  k::u8 value;
  asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
  return value;
}
} // namespace arch::x86_64
