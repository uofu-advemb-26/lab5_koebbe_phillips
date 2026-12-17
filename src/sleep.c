/**
 * @file
 * @brief Square-wave timing using the Pico SDK's relative sleep.  Doxygen + some code written by ChatGPT (its fairly repetitive stuff and this lab is about measurement really)
 */

#include <stdio.h>
#include <pico/stdlib.h>
#include "busy_wait.h"

/**
 * @brief Drive `OUT_PIN` with a sleep-based square wave.
 *
 * The nominal period is twice `DELAY_MS` because each sleep follows one
 * output transition. The `sleep_busy` build runs its workload before each
 * sleep, lengthening both halves of the period.
 */
int main(void)
{
    int toggle = 0;
    stdio_init_all();
    gpio_init(OUT_PIN);
    gpio_set_dir(OUT_PIN, GPIO_OUT);
    gpio_put(OUT_PIN, toggle);

    while (true) {
        toggle = !toggle;
        gpio_put(OUT_PIN, toggle);
        lab_busy_wait();
        sleep_ms(DELAY_MS);
    }
}
