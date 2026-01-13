#include "kernel/scheduler.h"

#include "kernel/serial.h"

namespace {
// task state for the cooperative scheduler.
enum class TaskState : k::u8 {
  kReady = 0,
  kRunning = 1,
  kFinished = 2,
};

struct Task {
  kernel::scheduler::TaskFn fn;
  void* context;
  const char* name;
  TaskState state;
};

constexpr k::usize kMaxTasks = 32;

Task g_tasks[kMaxTasks]{};
k::usize g_task_count = 0;
} // namespace

namespace kernel::scheduler {
void init() {
  g_task_count = 0;
  for (k::usize i = 0; i < kMaxTasks; ++i) {
    g_tasks[i] = Task{nullptr, nullptr, nullptr, TaskState::kFinished};
  }
}

bool add_task(TaskFn fn, void* context, const char* name) {
  if (!fn || g_task_count >= kMaxTasks) {
    return false;
  }
  Task& task = g_tasks[g_task_count++];
  task.fn = fn;
  task.context = context;
  task.name = name;
  task.state = TaskState::kReady;
  return true;
}

[[noreturn]] void run() {
  for (;;) {
    bool ran_task = false;
    for (k::usize i = 0; i < g_task_count; ++i) {
      Task& task = g_tasks[i];
      if (task.state != TaskState::kReady) {
        continue;
      }
      task.state = TaskState::kRunning;
      ran_task = true;
      const bool finished = task.fn(task.context);
      task.state = finished ? TaskState::kFinished : TaskState::kReady;
    }
    if (!ran_task) {
      // no runnable tasks, so halt until the next interrupt.
      asm volatile("hlt");
    }
  }
}
} // namespace kernel::scheduler
