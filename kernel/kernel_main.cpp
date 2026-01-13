#include "kernel/boot_info.h"
#include "kernel/console.h"
#include "kernel/interrupts.h"
#include "kernel/memory.h"
#include "kernel/scheduler.h"
#include "kernel/serial.h"

namespace {
// idle task that keeps the cpu busy without sleeping.
bool idle_task(void* /*context*/) {
  asm volatile("pause");
  return false;
}
} // namespace

extern "C" void kernel_main(const kernel::BootInfo* boot_info) {
  kernel::console::write("hello from kernel\n");
  kernel::serial::log(kernel::serial::Level::kInfo, "hello from kernel");
  kernel::memory::init(boot_info);
  kernel::serial::logf(kernel::serial::Level::kInfo,
                       "memory pages: total=%llu used=%llu",
                       kernel::memory::total_pages(),
                       kernel::memory::used_pages());
  kernel::interrupts::init();
  kernel::scheduler::init();
  kernel::scheduler::add_task(idle_task, nullptr, "idle");
  kernel::scheduler::run();
}
