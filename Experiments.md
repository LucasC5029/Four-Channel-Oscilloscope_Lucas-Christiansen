
# Experiments
Here I am going to explain each of my experiments in detail:

---

## 1. Frequency Stress Test  
**Goal:** Determine the maximum sampling frequency the microcontroller can handle without errors.

**Method:** Incrementally increased sampling frequency from 1 kHz to 16 kHz using hardware timer interrupts. Observed system stability and data integrity at each step.

**Observations:**
- At 1 kHz, 2 kHz, and 4 kHz, the system operated flawlessly.
- At 8 kHz and 16 kHz, performance remained stable with no dropped samples.

**Result:** The STM32L476RG successfully sustained 16 kHz sampling across all channels without timing jitter.

---

## 2. Moving Average Filter Implementation  
**Goal:** Reduce noise in ADC readings for smoother data visualization.

**Method:** Implemented a 16-sample moving average filter within the ISR. Compared raw ADC values to filtered values.

**Observations:**
- Raw data exhibited ±2 LSB noise.
- Filtered data reduced noise to ±0.5 LSB.

**Result:** Achieved a 50% reduction in quantization noise without introducing noticeable latency.

---

## 3. Variable Channel Architecture  
**Goal:** Enable dynamic configuration of 1–4 active channels without recompilation.

**Method:** Added a button-controlled channel selection mechanism and LED indicators for visual feedback.

**Observations:**
- Switching between channel configurations was seamless (<1 ms).
- LED bar graph provided clear status indication.

**Result:** System supports flexible channel management with minimal overhead.

---

## 4. Serial Bandwidth and Data Integrity  
**Goal:** Verify UART performance under full load conditions.

**Method:** Streamed data from 4 channels at 16 kHz over UART at 921.6 kbaud. Monitored for data loss and timing consistency.

**Observations:**
- No data corruption or dropped packets during extended tests.
- CPU load remained within acceptable limits.

**Result:** High-speed serial communication is reliable for continuous multi-channel streaming.

---

## 5. LED Indicator Feedback  
**Goal:** Assess usability of LED indicators for channel status.

**Method:** Rapidly switched channel configurations while observing LED response.

**Observations:**
- LEDs updated instantly with each button press.
- Provided intuitive feedback for active channel count.

**Result:** LED indicators significantly improved user experience during testing.

---

## 6. Button Debounce Reliability  
**Goal:** Eliminate false triggers caused by mechanical button bounce.

**Method:** Tested channel select and logging toggle buttons with and without software debounce.

**Observations:**
- Without debounce, multiple triggers occurred frequently.
- Adding a 10 ms debounce window resolved the issue.

**Result:** Software debounce ensures reliable button operation.

---

## 7. Real-Time Plotting Performance  
**Goal:** Evaluate responsiveness of PyQtGraph visualization under high-speed data streaming.

**Method:** Ran the Python plotter with 4 channels active at 16 kHz. Tested interactive commands (`start`, `stop`, `multiplier`) during live plotting.

****Observations:**
- Plot updates were smooth with minimal lag.
- Interactive commands worked without interrupting data flow.

**Result:** PyQtGraph provides efficient real-time visualization for high-frequency data. I eneded up removing the `start` and `stop` commands as they were not necessary. I kept the `multiplier` command to allow for adjusting the time scale on the fly. The `start` and `stop` functionality is now handled by the C code as the button will stop sending data and the graph will automatically stop updating when no data is received.

---

### Summary  
These experiments demonstrate the robustness and flexibility of the STM32L476RG-based data acquisition system. The successful implementation of high-frequency sampling, noise reduction, dynamic channel management, and reliable serial communication lays a solid foundation for further development and application in various data logging scenarios.

Now knowing the capabilities of the system and the limitations of pyqtgraph, if I could redo this project I would heavily change the way data is visualized. Pyqtgraph is not optimized for high frequency data visualization and while it worked for this project, a more efficient plotting library or custom visualization solution would be preferable for future iterations.