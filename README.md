# ArduinoBleFFT

Measure X-axis acceleration on the original **Arduino Nano 33 BLE (LSM9DS1)**, compute a 128-point real FFT and mean-square energy, and plot the results in MATLAB. The board streams over USB serial. The Rev2 uses a different IMU and needs a different driver.

## Quick start

Install PlatformIO Core or the PlatformIO IDE extension. Run commands from the repository root. PlatformIO installs the pinned CMSIS and sensor packages automatically.

| Environment | Input | Upload |
| --- | --- | --- |
| `nano33ble` (default) | Accelerometer X in g, nominal rate from the driver (119 Hz) | `pio run -e nano33ble -t upload` |
| `sine` | Synthetic 5 Hz sine at 100 Hz, no IMU initialization | `pio run -e sine -t upload` |

Start with `sine` to check the signal path. Run `pio device list` to identify the port. Close any serial monitor before opening it from MATLAB.

```matlab
addpath("scripts")
norm_energy             % Offline reference for the sine environment
plot_serial("COM10")    % Replace with your board's port
```

Use MATLAB with `serialport` support. Close the live figure to release the port. For a text-only view, run `pio device monitor`.

## Reading the results

Each window contains 100 samples. The firmware appends 28 zeros for the transform and reports 65 unscaled magnitudes, including DC and Nyquist. Bin k represents k × Fs / 128 Hz. For the sine test the largest bin is 6 (4.6875 Hz). The 5 Hz tone lies between bins.

Normalized energy is the mean of the 100 squared samples before padding. A unit sine over five cycles gives **0.5**. Accelerometer energy is in g² and includes gravity. No mean removal or taper is applied. Processing and transmission can leave gaps between windows.

## Serial format v1

Update firmware and MATLAB together. The old 9600-baud reader with numeric sync marker 55555 is incompatible. The new stream uses 115200 baud and one value per line, terminated by LF with optional CR.

| Line (1-based) | Value |
| --- | --- |
| 1 | `FFT1` starts a new frame |
| 2 | Nominal sample rate in Hz |
| 3–102 | 100 time samples |
| 103–167 | 65 FFT magnitudes in ascending frequency order |
| 168 | Mean square |
| 169 | DSP time in microseconds, excluding acquisition and serial output |

The reader discards incomplete frames when it sees the next marker.

## Build and verify without hardware

```sh
python -m pip install platformio==6.2.0 unicorn==2.1.4 pyelftools==0.33
pio run -e nano33ble -e sine
python tests/check_fft.py
```

The test runs the linked `mathCalc::analyze` function from both firmware images on an emulated Cortex-M4. It checks every bin against a direct DFT, checks mean square and verifies that the input survives processing. Cases cover silence, negative DC, Nyquist, an impulse and a 5 Hz sine. Sensor timing and USB communication require a board.
