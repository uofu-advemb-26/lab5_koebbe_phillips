/**
 * @file
 * @brief GPIO interrupt latency measurement from input edge to output edge. Doxygen + some code written by ChatGPT (its fairly repetitive stuff and this lab is about measurement really)
 */

#include <hardware/sync.h>
#include <pico/stdlib.h>
#include "busy_wait.h"

/**
 * @brief Mirror a rising or falling edge from `IN_PIN` to `OUT_PIN`.
 *
 * When both edges are pending, use the current input level. The `irq_busy`
 * build runs its workload before writing the output, adding to the measured
 * latency.
 *
 * @param[in] gpio GPIO that raised the interrupt.
 * @param[in] events Bitmask of pending GPIO interrupt events.
 */
static void irq_callback(uint gpio, uint32_t events)
{
    if (gpio != IN_PIN) {
        return;
    }

    bool level = events == (GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL)
        ? gpio_get(IN_PIN)
        : (events & GPIO_IRQ_EDGE_RISE) != 0;
    lab_busy_wait();
    gpio_put(OUT_PIN, level);
}

/** @brief Initialize both GPIOs, enable interrupts on both input edges, and wait. */
int main(void)
{
    stdio_init_all();

    gpio_init(IN_PIN);
    gpio_set_dir(IN_PIN, GPIO_IN);
    gpio_pull_down(IN_PIN); // keeps the input low when the signal generator isn't connected just for the hell of it

    gpio_init(OUT_PIN);
    gpio_put(OUT_PIN, gpio_get(IN_PIN));
    gpio_set_dir(OUT_PIN, GPIO_OUT);

    gpio_set_irq_enabled_with_callback(IN_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL,
                                       true, irq_callback);
    while (true) {
        __wfi();
    }
}
