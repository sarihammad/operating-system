#pragma once

namespace kernel::interrupts {
// initialize and load the interrupt descriptor table.
void init();

// enable cpu interrupts.
void enable();

// disable cpu interrupts.
void disable();
} // namespace kernel::interrupts
