#ifndef LAB_BUSY_WAIT_H
#define LAB_BUSY_WAIT_H

#include <stdint.h>

// Simulated work for the lab's "introduce a busy wait loop" step.
//
// BUSY_LOOPS is set only on the *_busy targets in src/CMakeLists.txt.
// When it is 0 (the default) the loop compiles away, so the plain targets
// behave exactly like the original handout code.
#ifndef BUSY_LOOPS
#define BUSY_LOOPS 0
#endif

static inline void lab_busy_wait(void)
{
#if BUSY_LOOPS > 0
    // Counter loop with an empty body. The volatile counter stops the
    // compiler from optimizing the loop away.
    for (volatile uint32_t i = 0; i < BUSY_LOOPS; i++) {
    }
#endif
}

#endif
