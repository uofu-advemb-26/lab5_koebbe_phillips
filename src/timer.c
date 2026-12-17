/**
 * @file
 * @brief Square-wave timing using a repeating hardware timer interrupt. Doxygen + some code written by ChatGPT (its fairly repetitive stuff and this lab is about measurement really)
 */

#include <hardware/sync.h>
#include <pico/stdlib.h>
#include "busy_wait.h"

static bool level = true;

/**
 * @brief Toggle `OUT_PIN` and run the optional workload in the timer interrupt.
 * @param[in] timer Repeating timer descriptor supplied by the Pico SDK.
 * @retval true Keep the repeating timer active.
 */
static bool timer_callback(__unused repeating_timer_t *timer)
{
    level = !level;
    gpio_put(OUT_PIN, level);
    lab_busy_wait();
    return true;
}

/**
 * @brief Start the repeating timer and wait for interrupts.
 *
 * The negative `DELAY_MS` interval anchors each deadline to the previous
 * scheduled start. A callback that finishes within its interval lets the next
 * callback run on schedule.
 */
int main(void)
{
    stdio_init_all();
    repeating_timer_t timer;
    gpio_init(OUT_PIN);
    gpio_put(OUT_PIN, level);
    gpio_set_dir(OUT_PIN, GPIO_OUT);

    hard_assert(add_repeating_timer_ms(-DELAY_MS, timer_callback, NULL, &timer));
    while (true) {
        __wfi();
    }
}
