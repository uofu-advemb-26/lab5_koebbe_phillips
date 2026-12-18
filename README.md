# Lab 5: Realtime

**Andrew Koebbe and William Phillips**

# Measurements
We set our delay to 100 ms, and every program toggles GP7, so our expected period is 200 ms (5 Hz) without a busy wait. The FreeRTOS tick rate is 1000 Hz, so one tick is 1 ms. All of our data was captured on the Analog Discovery 2 and exported as .csv files.

At the time bases we used to see the whole signal (160 ms/div and 480 ms/div), the scope was only sampling at 1.7 to 5.1 kHz. At that rate the on-screen measurements were off by several milliseconds. For example, the timer showed 194.64 ms and task_delay showed 203.93 ms, even though both signals line up with a 200 ms grid when you look at the raw data. This is the rounding problem the lab warns about, so we calculated all of our statistics from the .csv files instead. We found every rising edge where the signal crosses 1.65 V and took the time between them.

The time between samples in each capture sets how precise those numbers can be:

| Capture | Time between samples |
|---|---|
| sleep, timer, sleep with busy wait | 195 µs |
| task_delay, task_delay with busy wait, timer with busy wait | 586 µs |
| GPIO interrupt (both versions) | 324 µs |
| 1 tick, 2 threads | 1.25 µs |
| 3 threads | 3.67 µs |

## Sleep
The sleep program toggles the pin and then calls sleep_ms in a loop. Before the busy wait, we measured the period at 200.00 ms, which is 5.000 Hz with a 50% duty cycle. After the busy wait, we measured the period at 224.00 ms, which is 4.464 Hz with a 50% duty cycle. So that means we measured a total delay of 24 ms every period, or 12 ms every toggle.

This happens because sleep_ms starts counting after the work is done, so the busy wait gets added to every half period. That is a 12% error, or about 7.2 minutes lost every hour.

## Timer Delay
The timer program uses a repeating hardware timer interrupt. The delay is negative, so each callback is scheduled from the start of the previous one. Before the busy wait, we measured the period at 200.00 ms (5.000 Hz, 50% duty cycle). After the busy wait, we measured the period at 200.00 ms (5.000 Hz, 50% duty cycle). So, introducing the busy wait did not add any delay when using a timer for counting time. The next callback is scheduled from when the last one started, not from when it finished, so as long as the work takes less time than the period, the timer does not drift at all.

## Task Delay
The task_delay program runs a FreeRTOS task that toggles the pin and then calls vTaskDelay. Before the busy wait, we measured the period at 200.00 ms (5.000 Hz, 50% duty cycle). After the busy wait, we measured the period at 224.00 ms (4.464 Hz, 50% duty cycle). This is the same 24 ms of delay every period that we saw with sleep, because vTaskDelay also starts counting after the work is finished.

This could be fixed by using vTaskDelayUntil, which schedules from a fixed starting point the same way the timer does.

## Statistics

| Program | Mean | Min | Max | Std Dev | Count | Frequency | Duty Cycle |
|---|---|---|---|---|---|---|---|
| sleep | 199.9998 ms | 199.9994 ms | 200.0003 ms | 0.27 µs | 7 | 5.000 Hz | 50.0% |
| timer | 199.9982 ms | 199.9976 ms | 199.9986 ms | 0.32 µs | 7 | 5.000 Hz | 50.0% |
| task_delay | 200.0004 ms | 199.9099 ms | 200.0856 ms | 71.2 µs | 22 | 5.000 Hz | 50.0% |
| sleep with busy wait | 223.9955 ms | 223.9834 ms | 224.0051 ms | 7.86 µs | 6 | 4.464 Hz | 50.0% |
| timer with busy wait | 200.0004 ms | 199.9102 ms | 200.0862 ms | 71.1 µs | 22 | 5.000 Hz | 50.0% |
| task_delay with busy wait | 224.0027 ms | 223.9148 ms | 224.0963 ms | 70.0 µs | 20 | 4.464 Hz | 50.0% |

The first edge of the task_delay capture was cut off by the start of the recording, so we left it out.

## Jitter
The standard deviations in the table are mostly set by how often the scope sampled, not by the Pico. The three captures taken at 586 µs between samples all have a standard deviation of about 70 µs, which is what you get when each edge can land anywhere inside one sample window. The captures taken at 195 µs between samples show less than 1 µs, because the 200 ms period lines up almost exactly with the sample clock, so every edge lands in the same spot. Either way, any real jitter on the Pico is smaller than our measurements can show.

## Drift
Drift is measured in parts per million. It is really seconds of error per second, so the units cancel out. To get drift over an hour you multiply by 3600 seconds.

Using the mean periods from our .csv files:

| Program | Mean Period | Error | Drift | Drift per Hour |
|---|---|---|---|---|
| sleep | 199.9998 ms | -0.2 µs | -1 ppm | -0.004 s |
| timer | 199.9982 ms | -1.8 µs | -9 ppm | -0.032 s |
| task_delay | 200.0004 ms | +0.4 µs | +2 ppm | +0.007 s |

These numbers are smaller than what our captures can actually resolve. Each edge time can be off by up to one sample. For the sleep capture that is 195 µs spread over 7 periods (1.4 s), and for task_delay it is 586 µs spread over 22 periods (4.4 s). Both work out to about 140 ppm:

- 195 µs / 1.4 s ≈ 140 ppm
- 140 ppm × 3600 s ≈ 0.5 s

So all we can say for sure is that all three methods drift by less than about 0.5 seconds per hour. We could not tell them apart because they all run off the same 12 MHz crystal, so they should drift together.

## GPIO Interrupt
We drove GP6 with a 10 Hz square wave from 0 to 3.3 V from the signal generator. Channel 2 is the signal generator and channel 1 is the GP7 output. The Pico toggles GP7 on every input edge, so both signals are 10 Hz, and we measured the time from each input edge to the matching output edge.

Without a busy wait, the output edges lined up with the input edges to within one sample (324 µs) on all 52 edges, so the delay was too small for this capture to measure. You can see this in the photo, where the two channels sit right on top of each other.

When we added a busy wait before the toggle, the delay increased to 12.00 ms. This is the same 12 ms that the busy wait added to each toggle in the sleep and task_delay programs, so the work done before the output adds directly to the latency. You can see the gap between the two channels in the busy wait photo.

| Version | Mean | Min | Max | Std Dev | Count |
|---|---|---|---|---|---|
| No busy wait | under 324 µs | | | | 52 |
| With busy wait | 12.00 ms | 11.99 ms | 12.03 ms | 13 µs | 52 |

## Task Delay with two threads
For this part we changed task_delay so the toggle task waits only one tick. With only the toggle task running, the period was 2.00 ms (500 Hz), which is what one tick per toggle should give.

**Prediction for 2 threads:** When the toggle task wakes up after its one tick, it has to share the CPU with the spinning thread. FreeRTOS time slices between tasks of equal priority on every tick, and a task that just woke up gets placed right after the one currently running. With only two tasks, that means the toggle task gets the very next turn, so we predicted no change from a single task: 1 ms per half period and a 2 ms period.

When we added a second thread with the same priority that only had a while(1) loop in its body, the period of the output was 2.00 ms (500 Hz) with a 50% duty cycle. This means that the second task didn't add any delay to the period.

**Prediction for 3 threads:** With two spinning threads, the toggle task wakes up and usually ends up waiting behind the other spinner for one more tick before it gets to run. We predicted each half period would grow to 2 ms, for a 4 ms period.

When we added an additional thread (now up to three threads, two of which are a while(1) loop), the period increased to 4.00 ms (250 Hz), with each half period at 2.00 ms. This is double the expected period.

| Threads | Mean | Min | Max | Count | Frequency | Duty Cycle |
|---|---|---|---|---|---|---|
| 1 | 2.0000 ms | 2.0000 ms | 2.0000 ms | 4 | 500.0 Hz | 50.0% |
| 2 | 2.0000 ms | 2.0000 ms | 2.0000 ms | 4 | 500.0 Hz | 50.0% |
| 3 | 3.9999 ms | 3.9997 ms | 4.0001 ms | 6 | 250.0 Hz | 50.0% |

Both predictions matched. The main takeaway is that vTaskDelay only guarantees when a task becomes ready again, not when it actually runs. If other tasks at the same priority never block, the delayed task has to wait its turn, and adding one more thread doubled our period.

# Requirements
Based on these results, if we were writing timing requirements for a system on this board:

- Anything that needs a steady period while doing real work should use a hardware timer or vTaskDelayUntil, not sleep or vTaskDelay. Those two add the work time to every period.
- Interrupt response is under 324 µs when the handler is short, which was the limit of what we could measure. Any work done before the important output adds directly to the latency, as the 12 ms busy wait showed.
- Long term accuracy is set by the crystal. Over an hour we measured less than about 0.5 s of drift, which would be up to about 12 seconds per day. A system that needs real wall clock time over days would need to sync with an outside source, like NTP.
- In FreeRTOS, a task that has to meet a deadline should not share its priority with tasks that never block.

# Photos

| Measurement | Photo |
|---|---|
| sleep | ![Lab5_SleepTiming](photos/Lab5_SleepTiming.png) |
| sleep with busy wait | ![Lab5_SleepBusy](photos/Lab5_SleepBusy.png) |
| timer | ![Lab5_Timer](photos/Lab5_Timer.png) |
| timer with busy wait | ![Lab5_TimerBusy](photos/Lab5_TimerBusy.png) |
| task_delay | ![Lab5_TaskDelay](photos/Lab5_TaskDelay.png) |
| task_delay with busy wait | ![Lab5_TaskDelayBusy](photos/Lab5_TaskDelayBusy.png) |
| 1 tick | ![Lab5_TaskDelay1Tick](photos/Lab5_TaskDelay1Tick.png) |
| 2 threads | ![Lab5_TaskDelay2Threads](photos/Lab5_TaskDelay2Threads.png) |
| 3 threads | ![lab5_TaskDelay3Threads](photos/lab5_TaskDelay3Threads.png) |
| Interrupt latency | ![lab5_irqDelay](photos/lab5_irqDelay.png) |
| Interrupt latency with busy wait | ![lab5_IrqBusy](photos/lab5_IrqBusy.png) |

# Raw Data

| Measurement | File |
|---|---|
| sleep | [Lab_5_SleepRawData.csv](data/Lab_5_SleepRawData.csv) |
| sleep with busy wait | [Lab_5_SleepBusyRawData.csv](data/Lab_5_SleepBusyRawData.csv) |
| timer | [Lab_5_TimerRawData.csv](data/Lab_5_TimerRawData.csv) |
| timer with busy wait | [Lab_5_TimerBusyRawData.csv](data/Lab_5_TimerBusyRawData.csv) |
| task_delay | [Lab_5_taskDelayRawData.csv](data/Lab_5_taskDelayRawData.csv) |
| task_delay with busy wait | [Lab_5_TaskDelayBusyRawData.csv](data/Lab_5_TaskDelayBusyRawData.csv) |
| 1 tick | [Lab_5_TaskDelay1Tick.csv](data/Lab_5_TaskDelay1Tick.csv) |
| 2 threads | [Lab_5_TaskDelay2threads.csv](data/Lab_5_TaskDelay2threads.csv) |
| 3 threads | [Lab_5_TaskDelay3threads.csv](data/Lab_5_TaskDelay3threads.csv) |
| Interrupt latency | [Lab_5_irqDelayRawData.csv](data/Lab_5_irqDelayRawData.csv) |
| Interrupt latency with busy wait | [Lab_5_irqDelayBusyRawData.csv](data/Lab_5_irqDelayBusyRawData.csv) |
