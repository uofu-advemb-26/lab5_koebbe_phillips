#include <stdio.h>
#include <pico/stdlib.h>
#include <FreeRTOS.h>
#include <task.h>
#include "busy_wait.h"

// Activity 3 builds set these in src/CMakeLists.txt. By default it delays
// DELAY_MS and has no extra threads, same as the original lab file.
#ifndef DELAY_TICKS
#define DELAY_TICKS pdMS_TO_TICKS(DELAY_MS)
#endif
#ifndef SPIN_THREADS
#define SPIN_THREADS 0
#endif

void main_task(__unused void *params)
{
    int toggle = 0;
    while (1) {
        toggle = !toggle;
        gpio_put(OUT_PIN, toggle);
        lab_busy_wait(); // no-op unless built as task_delay_busy
        vTaskDelay(DELAY_TICKS);
    }
}

// Extra thread for activity 3, it doesn't do anything, just spins forever
void spin_task(__unused void *params)
{
    while (1);
}

int main(void)
{
    stdio_init_all();
    gpio_init(OUT_PIN);
    gpio_set_dir(OUT_PIN, GPIO_OUT);
    const char *rtos_name = "FreeRTOS";
    TaskHandle_t task;
    xTaskCreate(main_task, "MainThread",
                configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1UL, &task);
    // Spin threads get the same priority as MainThread
    for (int i = 0; i < SPIN_THREADS; i++) {
        xTaskCreate(spin_task, "SpinThread",
                    configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1UL, NULL);
    }
    vTaskStartScheduler();
    return 0;
}
