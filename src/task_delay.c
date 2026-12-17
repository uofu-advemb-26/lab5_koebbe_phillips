/**
 * @file
 * @brief GPIO timing using FreeRTOS delays and equal-priority time slicing. Doxygen + some code written by ChatGPT (its fairly repetitive stuff and this lab is about measurement really)
 */

#include <pico/stdlib.h>
#include <FreeRTOS.h>
#include <task.h>
#include "busy_wait.h"

#ifndef DELAY_TICKS
/** @brief Delay in scheduler ticks between output transitions. */
#define DELAY_TICKS pdMS_TO_TICKS(DELAY_MS)
#endif
#ifndef SPIN_THREADS
/** @brief Number of continuously ready tasks to run alongside the output task. */
#define SPIN_THREADS 0
#endif

/**
 * @brief Toggle `OUT_PIN`, run the optional workload, and block for `DELAY_TICKS`.
 *
 * The delay controls when the task becomes ready. The next edge occurs when
 * the scheduler gives it CPU time.
 *
 * @param[in] params Task context argument, unused.
 */
static void delay_task(__unused void *params)
{
    bool level = false;
    while (true) {
        level = !level;
        gpio_put(OUT_PIN, level);
        lab_busy_wait();
        vTaskDelay(DELAY_TICKS);
    }
}

/**
 * @brief Stay ready without blocking or yielding so equal-priority tasks share CPU time.
 * @param[in] params Task context argument, unused.
 */
static void spin_task(__unused void *params)
{
    while (true) {
    }
}

/** @brief Start the scheduler with the output task and any same-priority spin tasks. */
int main(void)
{
    stdio_init_all();
    gpio_init(OUT_PIN);
    gpio_set_dir(OUT_PIN, GPIO_OUT);
    const UBaseType_t priority = tskIDLE_PRIORITY + 1;
    hard_assert(xTaskCreate(delay_task, "MainThread", configMINIMAL_STACK_SIZE,
                            NULL, priority, NULL) == pdPASS);
    for (int i = 0; i < SPIN_THREADS; i++) {
        hard_assert(xTaskCreate(spin_task, "SpinThread", configMINIMAL_STACK_SIZE,
                                NULL, priority, NULL) == pdPASS);
    }
    vTaskStartScheduler();
    panic("FreeRTOS scheduler failed to start");
}
