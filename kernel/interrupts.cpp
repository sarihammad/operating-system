#include "kernel/interrupts.h"

#include "kernel/serial.h"
#include "kernel/types.h"

namespace {
// interrupt frame pushed by the cpu on entry.
struct InterruptFrame {
  k::u64 rip;
  k::u64 cs;
  k::u64 rflags;
  k::u64 rsp;
  k::u64 ss;
};

// idt entry structure for x86_64.
struct IdtEntry {
  k::u16 offset_low;
  k::u16 selector;
  k::u8 ist;
  k::u8 type_attr;
  k::u16 offset_mid;
  k::u32 offset_high;
  k::u32 zero;
};

// idt pointer structure for lidt.
struct IdtPointer {
  k::u16 limit;
  k::u64 base;
};

constexpr k::u8 kIdtTypeInterruptGate = 0x8E;
constexpr k::u16 kCodeSelector = 0x08;

IdtEntry g_idt[256]{};

// default handler for interrupts without error codes.
__attribute__((interrupt)) void default_isr(InterruptFrame* /*frame*/) {
  kernel::serial::log(kernel::serial::Level::kError, "unhandled interrupt");
  for (;;) {
    asm volatile("hlt");
  }
}

// default handler for interrupts with error codes.
__attribute__((interrupt)) void default_isr_error(InterruptFrame* /*frame*/,
                                                  k::u64 /*error_code*/) {
  kernel::serial::log(kernel::serial::Level::kError, "unhandled interrupt with error");
  for (;;) {
    asm volatile("hlt");
  }
}

// set an idt entry for a handler function.
void set_gate(k::u8 vector, void* isr) {
  const k::u64 addr = reinterpret_cast<k::u64>(isr);
  IdtEntry& entry = g_idt[vector];
  entry.offset_low = static_cast<k::u16>(addr & 0xFFFF);
  entry.selector = kCodeSelector;
  entry.ist = 0;
  entry.type_attr = kIdtTypeInterruptGate;
  entry.offset_mid = static_cast<k::u16>((addr >> 16) & 0xFFFF);
  entry.offset_high = static_cast<k::u32>((addr >> 32) & 0xFFFFFFFF);
  entry.zero = 0;
}

// return true if a vector pushes an error code.
bool has_error_code(k::u8 vector) {
  switch (vector) {
    case 8:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 17:
      return true;
    default:
      return false;
  }
}
} // namespace

namespace kernel::interrupts {
void init() {
  for (k::u16 i = 0; i < 256; ++i) {
    if (has_error_code(static_cast<k::u8>(i))) {
      set_gate(static_cast<k::u8>(i), reinterpret_cast<void*>(default_isr_error));
    } else {
      set_gate(static_cast<k::u8>(i), reinterpret_cast<void*>(default_isr));
    }
  }

  IdtPointer idt_ptr{};
  idt_ptr.limit = static_cast<k::u16>(sizeof(g_idt) - 1);
  idt_ptr.base = reinterpret_cast<k::u64>(&g_idt[0]);

  asm volatile("lidt %0" : : "m"(idt_ptr));
}

void enable() {
  asm volatile("sti");
}

void disable() {
  asm volatile("cli");
}
} // namespace kernel::interrupts
