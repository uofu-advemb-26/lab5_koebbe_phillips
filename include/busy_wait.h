/**
 * @file
 * @brief Build-configurable CPU workload for the Lab 5 timing measurements.
 */

#ifndef LAB_BUSY_WAIT_H
#define LAB_BUSY_WAIT_H

#include <stdint.h>

#ifndef BUSY_LOOPS
/** @brief Counter iterations, set by CMake for the busy-wait variants. */
#define BUSY_LOOPS 0
#endif

/**
 * @brief Run the configured number of iterations in the calling context.
 *
 * A volatile counter keeps the workload in the generated code. A loop count
 * of zero compiles out the workload in the baseline builds.
 */
static inline void lab_busy_wait(void)
{
#if BUSY_LOOPS > 0
    for (volatile uint32_t i = 0; i < BUSY_LOOPS; i++) {
    }
#endif
}

#endif
