import serial
import pyqtgraph as pg
from pyqtgraph.Qt import QtWidgets
import numpy as np
import sys
import threading

# Serial settings
PORT = 'COM3'  # Change to your STM32 port
BAUD = 921600 
BUFFER_SIZE = 300
SAMPLE_INTERVAL_US = 62.5  # 16 kHz

# Default settings
multiplier = 1.0
plotting_enabled = True
# Data arrays

DELETE_WINDOW_MS = 100.0  # default 100 ms (changeable)

# Timestamp wrap settings
TIME_WRAP_MS = 5000.0  # wrap interval in ms

# Data arrays (circular time grid)
CH1_data = np.full(BUFFER_SIZE, np.nan)
CH2_data = np.full(BUFFER_SIZE, np.nan)
CH3_data = np.full(BUFFER_SIZE, np.nan)
CH4_data = np.full(BUFFER_SIZE, np.nan)
# Time grid evenly spaced from 0 .. TIME_WRAP_MS (endpoint exclusive)
Time_Stamp = np.linspace(0.0, TIME_WRAP_MS, BUFFER_SIZE, endpoint=False)
BIN_MS = TIME_WRAP_MS / BUFFER_SIZE

# Serial connection
ser = serial.Serial(PORT, BAUD)

# PyQtGraph setup
app = QtWidgets.QApplication([])
win = pg.GraphicsLayoutWidget(show=True, title="STM32 Oscilloscope")
win.resize(900, 600)
plot = win.addPlot(title="Live Data")
plot.showGrid(x=True, y=True)
plot.setYRange(-3.5, 3.5)  # Bipolar range: -3.3V to +3.3V

curve1 = plot.plot(pen='y', name="Channel 1")
curve2 = plot.plot(pen='c', name="Channel 2")
curve3 = plot.plot(pen='g', name="Channel 3")
curve4 = plot.plot(pen='r', name="Channel 4")

# Hide all curves initially
curve1.hide()
curve2.hide()
curve3.hide()
curve4.hide()

# Axis labels
plot.setLabel('left', 'Voltage (V)')
plot.setLabel('bottom', 'Time (ms)')

def update():
    global CH1_data, CH2_data, CH3_data, CH4_data, Time_Stamp 
    if plotting_enabled and ser.in_waiting:
        line = ser.readline().decode('ascii', errors='ignore').strip()
        try:
            values = list(map(int, line.split(',')))
            num_channels = len(values) - 1  # Last value is timestamp
            
            # Convert from bipolar range: center at 0V (10-bit ADC, midpoint 512)
            voltages = [((v) * 3.3 / 1023) * multiplier for v in values[:-1]]
            timestamp_ms = (values[-1] / 1000.0)  # Convert us to ms

            # Map timestamp int o 0..TIME_WRAP_MS (oscilloscope-style wrap)
            t_mod = timestamp_ms % TIME_WRAP_MS
            # Determine bin index on the circular time grid
            bin_idx = int((t_mod / TIME_WRAP_MS) * BUFFER_SIZE) % BUFFER_SIZE

            # Compute number of bins to clear (DELETE_WINDOW_MS) and clear them
            delete_bins = max(1, int(round(DELETE_WINDOW_MS / BIN_MS)))
            for d in range(delete_bins):
                idx = (bin_idx + d) % BUFFER_SIZE
                CH1_data[idx] = np.nan
                CH2_data[idx] = np.nan
                CH3_data[idx] = np.nan
                CH4_data[idx] = np.nan

            # Place new sample(s) into their bin(s). We write the most recent
            # value into the target bin. If multiple channels present, fill
            # their respective arrays; otherwise leave NaN.
            if num_channels >= 1:
                CH1_data[bin_idx] = voltages[0]
            if num_channels >= 2:
                CH2_data[bin_idx] = voltages[1]
            if num_channels >= 3:
                CH3_data[bin_idx] = voltages[2]
            if num_channels >= 4:
                CH4_data[bin_idx] = voltages[3]

            # Display x axis is the fixed Time_Stamp grid (0..TIME_WRAP_MS)
            x_display = Time_Stamp
            
            # Update with new values and show/hide curves based on active channels
            if num_channels >= 1:
                curve1.setData(x_display, CH1_data)
                curve1.show()
            else:
                curve1.hide()

            if num_channels >= 2:
                curve2.setData(x_display, CH2_data)
                curve2.show()
            else:
                curve2.hide()

            if num_channels >= 3:
                curve3.setData(x_display, CH3_data)
                curve3.show()
            else:
                curve3.hide()

            if num_channels >= 4:
                curve4.setData(x_display, CH4_data)
                curve4.show()
            else:
                curve4.hide()
                
        except ValueError:
            pass

timer = pg.QtCore.QTimer()
timer.timeout.connect(update)
timer.start(1)

# Terminal conversation in a separate thread
def terminal_interface():
    global multiplier, plotting_enabled
    print("Interactive Commands: multiplier, start, stop, help")
    while True:
        cmd = input(">> ").strip().lower()
        if cmd == "help":
            print("Commands:\n multiplier - set voltage multiplier\n start - start plotting\n stop - stop plotting")
        elif cmd == "multiplier":
            try:
                multiplier = float(input("Enter multiplier: "))
                print(f"Multiplier set to {multiplier:.2f}")
            except ValueError:
                print("Invalid input.")
        elif cmd == "start":
            plotting_enabled = True
            print("Plotting started.")
        elif cmd == "stop":
            plotting_enabled = False
            print("Plotting stopped.")
        else:
            print("Unknown command. Type 'help' for options.")

threading.Thread(target=terminal_interface, daemon=True).start()

if __name__ == '__main__':
    if (sys.flags.interactive != 1) or not hasattr(QtWidgets, 'PYQT_VERSION'):
        QtWidgets.QApplication.instance().exec_()