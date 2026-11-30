# Lab 5 programs. Each one toggles OUT_PIN so its timing can be measured on
# the oscilloscope.
#
# Override any of these at configure time, for example:
#   cmake -B build -DDELAY_MS=10 -DBUSY_LOOPS=250000
set(DELAY_MS   100    CACHE STRING "Delay between OUT_PIN toggles, in ms")
set(OUT_PIN    7      CACHE STRING "GPIO toggled by every program (probe this)")
set(IN_PIN     6      CACHE STRING "GPIO input driven by the function generator (irq programs)")
set(BUSY_LOOPS 125000 CACHE STRING "Busy-wait loop iterations in the *_busy programs")
option(LAB_STDIO_USB "stdio over USB (lets picotool reboot the board itself). OFF uses UART instead." ON)

add_compile_definitions(
    DELAY_MS=${DELAY_MS}
    IN_PIN=${IN_PIN}
    OUT_PIN=${OUT_PIN}
    )

find_program(OPENOCD openocd)

# lab_program(<name> <source> [BUSY] [LIBS <libraries>...] [DEFS <defines>...])
#
# Builds <name>.elf/.uf2 from <source> and adds two ways to load it:
#   flash_<name>    over USB with picotool
#   openocd_<name>  through a debug probe (only if openocd is installed)
# BUSY compiles in the busy-wait loop from include/busy_wait.h.
function(lab_program name source)
    cmake_parse_arguments(ARG "BUSY" "" "LIBS;DEFS" ${ARGN})

    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE pico_stdlib ${ARG_LIBS})
    if(ARG_BUSY)
        target_compile_definitions(${name} PRIVATE BUSY_LOOPS=${BUSY_LOOPS})
    endif()
    if(ARG_DEFS)
        target_compile_definitions(${name} PRIVATE ${ARG_DEFS})
    endif()

    if(LAB_STDIO_USB)
        pico_enable_stdio_usb(${name} 1)
        pico_enable_stdio_uart(${name} 0)
    else()
        pico_enable_stdio_usb(${name} 0)
        pico_enable_stdio_uart(${name} 1)
    endif()

    pico_add_extra_outputs(${name})

    add_custom_target(flash_${name}
        picotool load -fx $<TARGET_FILE:${name}>
        DEPENDS ${name}
        VERBATIM)

    if(OPENOCD)
        set(openocd_scripts "")
        if(OPENOCD_PATH)
            set(openocd_scripts -s ${OPENOCD_PATH})
        endif()
        add_custom_target(openocd_${name}
            ${OPENOCD} ${openocd_scripts}
                -f interface/cmsis-dap.cfg -f target/rp2040.cfg
                -c "adapter speed 5000"
                -c "program \"$<TARGET_FILE:${name}>\" verify reset exit"
            DEPENDS ${name}
            VERBATIM)
    endif()
endfunction()

set(FREERTOS_LIBS
    pico_multicore
    pico_async_context_freertos
    FreeRTOS-Kernel-Heap4
    )

# Activity 1: jitter and drift of three ways to keep time.
lab_program(sleep           sleep.c)
lab_program(sleep_busy      sleep.c      BUSY)
lab_program(timer           timer.c)
lab_program(timer_busy      timer.c      BUSY)
lab_program(task_delay      task_delay.c      LIBS ${FREERTOS_LIBS})
lab_program(task_delay_busy task_delay.c BUSY LIBS ${FREERTOS_LIBS})

# Activity 2: interrupt latency.
lab_program(irq      gpio_interrupt.c)
lab_program(irq_busy gpio_interrupt.c BUSY)

# Activity 3: RTOS scheduler with a 1 tick delay. 1tick has no extra threads
# to compare against, 2threads adds one spin thread and 3threads adds two.
lab_program(task_delay_1tick    task_delay.c LIBS ${FREERTOS_LIBS} DEFS DELAY_TICKS=1)
lab_program(task_delay_2threads task_delay.c LIBS ${FREERTOS_LIBS} DEFS DELAY_TICKS=1 SPIN_THREADS=1)
lab_program(task_delay_3threads task_delay.c LIBS ${FREERTOS_LIBS} DEFS DELAY_TICKS=1 SPIN_THREADS=2)

# RTC alarm example (not part of a measured activity).
lab_program(rtc rtc.c LIBS hardware_rtc pico_cyw43_arch_none)
