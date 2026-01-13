#pragma once

#include "kernel/types.h"

namespace kernel::scheduler {
// task function returns true when finished, false to stay scheduled.
using TaskFn = bool (*)(void* context);

// initialize the scheduler state.
void init();

// add a cooperative task to the scheduler.
bool add_task(TaskFn fn, void* context, const char* name);

// run the scheduler loop.
[[noreturn]] void run();
} // namespace kernel::scheduler
