# ESP32-S3 Baby Monitor

## 1. Project Overview

An ESP32-S3 listens through an INMP441 microphone and classifies one second of audio at a time as `crying` or `noise`. Inference runs on the board. ESP RainMaker provides remote monitoring, crying status, and mobile alerts. The monitor sends status and alert requests without uploading microphone audio.

This educational prototype cannot replace adult supervision. See [Limitations](#19-limitations) for known false positives.

## 2. Features

- Read **Monitoring** and **Baby crying** in the ESP RainMaker mobile app.
- View both confidence percentages, inference time, confirmed state, and task stack headroom over serial.
- Count confirmed episodes locally and save the cumulative total in nonvolatile storage (NVS).
- Continue classifying locally through connection outages and refresh cloud status after reconnecting.

## 3. Learning Objectives

Capture signed PCM samples over I2S, run a quantized classifier on a microcontroller, coordinate FreeRTOS tasks, and test how confidence thresholds and network failures affect notifications.

## 4. System Architecture

```text
INMP441 → AppAudio → AppML → AppEvents → AppRmaker → ESP RainMaker → Mobile app
                                ↓
                         NVS episode total
```

[AppML](main/AppML.cpp) uses Edge Impulse project **1191901**, deployment **2**. Each 16,000-sample mono window is scaled by 1/32768. The spectrogram produces 6,435 features for the INT8 EON-compiled classifier. Its labels are ordered `crying`, then `noise`.

## 5. FreeRTOS Architecture

[main.cpp](main/main.cpp) initializes diagnostics, NVS, event state, networking, and audio. Capture starts after both audio tasks are created. The main task handles RainMaker updates and periodic work so the capture loop can keep reading the microphone.

## 6. Hardware / Simulated Components

Use an ESP32-S3 DevKit V1, an INMP441 I2S breakout, jumper wires, and a USB data cable. The configured board profile is `esp32-s3-devkitc-1` with 4 MiB flash, DIO at 40 MHz. The default configuration works without PSRAM. Native tests simulate device and cloud interfaces on the development computer.

## 7. Pin Configuration

Disconnect power before wiring. The pin assignments are defined in [AudioSamples.hpp](main/AudioSamples.hpp).

| INMP441 | ESP32-S3 | Function |
|---|---|---|
| VDD | 3V3 | Microphone supply |
| GND | GND | Common ground |
| SCK / BCLK | GPIO4 | Bit clock |
| WS / LRCL | GPIO5 | Word select |
| SD / DOUT | GPIO6 | Data into ESP32-S3 |
| L/R | GND | Left channel |

## 8. Task Design

| Task | Responsibility | Priority | Stack allocation |
|---|---|---|---|
| `feed` | Read 160 stereo pairs per block and assemble a one-second left-channel window | 6 | 4,096 bytes |
| `action` | Check input, classify the window, update state, and log results on core 1 | 4 | 12,288 bytes |
| Main | Process connection changes, report status, and service diagnostics | ESP-IDF default | ESP-IDF default |

[AppMem](main/AppMem.cpp) uses a ten-second timer to request heap and stack diagnostics. The main task also saves the episode total when it has changed.

## 9. Inter-Task Communication

Two reusable audio frames circulate through a two-entry available queue and a one-entry ready queue. The queues carry pointers. A short read or DMA overrun discards the incomplete window. A sequence gap interrupts a pending detection streak.

The inference task updates mutex-protected event state. A confirmed transition wakes the main task, which reads the latest state before reporting it.

## 10. State Machine

| Condition | Result |
|---|---|
| Two consecutive valid windows with crying confidence ≥80% | Confirm crying and increment the episode counters |
| Three consecutive valid windows with crying confidence ≤40% | Clear confirmed crying |
| A valid score misses the current transition threshold | Reset that streak and retain the current state |
| Invalid inference or stale input | Invalidate the crying state and reset the streak |

**Monitoring** tracks whether a successful inference occurred within the last four seconds. A single rejected window can invalidate a prediction while monitoring remains active. The firmware refreshes Monitoring after reconnection, shortly after a change, and periodically while online.

A new episode can request a **Baby crying detected** alert when the 120-second cooldown permits. Episodes during the cooldown still count. Missed alerts are not replayed after reconnecting.

## 11. Repository Structure

| Path | Contents |
|---|---|
| [main/](main/) | Application entry point, audio, inference, events, RainMaker, and diagnostics |
| [models/ei/](models/ei/) | Generated model, SDK subset, and ESP-IDF integration |
| [pio_tests/](pio_tests/) | PlatformIO Unity suites and native build helper |
| [tests/](tests/) | Regression scripts, hardware mocks, and real-model smoke test |
| [platformio.ini](platformio.ini) | Monitor, diagnostics, and native environments |
| [monitor.csv](monitor.csv) | Monitor partition layout, including NVS and RainMaker factory data |
| [partitions.csv](partitions.csv) | Separate diagnostics partition layout |

## 12. Getting Started

Install PlatformIO Core or the PlatformIO IDE extension for VS Code. Open the project root. Native tests require GCC and G++ with C++20 support on your PATH. On Windows, open a PlatformIO PowerShell terminal and identify the board's USB serial port.

```powershell
pio --version
pio device list
```

The project pins Espressif32 6.12.0 and ESP-IDF 5.5.0. The first build may download packages. The trained model is included.

## 13. Building the Project

Build the default monitor and verify the resulting image without connecting the board.

```powershell
pio run -e monitor
python tests/check_build.py monitor
```

The image is written to `.pio/build/monitor/firmware.bin`. For a hardware diagnostics build, use `pio run -e diagnostics`. The diagnostics environment uses a different partition layout and omits audio and cloud monitoring.

For an initial installation on a compatible board, confirm the flash configuration and back up any existing data first. A normal upload writes the bootloader, partition table, and application. Replace COM9 with the port reported by PlatformIO and close any open serial monitor before uploading.

```powershell
$port = "COM9"
pio run -e monitor -t upload --upload-port $port
pio device monitor --port $port --baud 115200
```

On first boot, use **Add Device** in the ESP RainMaker mobile app. Use the device name and proof of possession from the serial pairing output for SoftAP provisioning. Keep the pairing details private. Connect the board to Wi-Fi and enable app notifications. Subsequent boots reuse saved credentials.

## 14. Running the Wokwi Simulation

This repository has no Wokwi configuration. Use the native tests for repeatable checks on a computer. Use the physical board for microphone capture, Wi-Fi provisioning, and mobile notification checks.

## 15. Unit Testing

Run the five Unity suites from the project root. Verbose mode displays each test name and its result.

```powershell
pio test -e native -v
```

| Suite | Passed |
|---|---:|
| Audio acquisition and cleanup | 5 |
| Crying transitions and counters | 4 |
| ML input and result validation | 4 |
| Network policy | 4 |
| RainMaker reporting and alerts | 3 |

**Unity recorded 20 passed, 0 failed, 0 ignored.** The ML suite uses a controlled classifier stub. The separate smoke test runs the actual exported classifier.

## 16. Static Code Analysis

```powershell
pio check -e native
```

Cppcheck analyzes the native test sources and the code they include. **Cppcheck reported 0 high, 0 medium, 19 low.** The check passed. Low-severity findings include conditions fixed by the hardware mocks and style suggestions.

## 17. Functional Verification

Run the additional host checks with Python and a native C++ compiler.

```powershell
python tests/audio_faults.py
python tests/network.py
python tests/simulate.py --test
python tests/model_smoke.py
```

For physical verification, watch the serial monitor at 115200 baud. Compare the following observations with the mobile app.

| Check | Expected observation |
|---|---|
| Start with the microphone connected | Successful inference produces live scores. Monitoring becomes true once the device reports to RainMaker. |
| Play a known crying recording | Check whether two consecutive scores reach 80%, then verify the confirmed state and eligible mobile alert. |
| Return to quiet audio | Three consecutive scores at or below 40% clear the crying state. |
| Interrupt and restore Wi-Fi | Serial inference continues. Check that the app refreshes both parameters after reconnection. |
| Play fan and phone-speaker noise | Record any false confirmations and compare them with the serial confidence values. |

## 18. Engineering Decisions

The left I2S slot supplies signed 16-bit PCM from the upper half of each 32-bit word. Reusing two buffers bounds memory use. Separate activation and clearance thresholds reduce rapid state changes. Periodic reporting gives the device another opportunity to send status if an earlier update was lost.

## 19. Limitations

**Loud non-crying sounds near the INMP441 microphone may sometimes be incorrectly detected as baby crying.** Phone-speaker white noise and repeated mixed tones have produced false confirmations. Confidence scores cannot establish that a baby is crying.

Remote updates require connectivity. A successful report submission does not prove that the phone received a notification. The ten-second persistence interval also means a sudden power loss can lose recent counter changes.

## 20. Future Improvements

Evaluate longer, independent recordings from different rooms and microphones. Measure missed cries, false episodes, and confirmation delay separately. Check notification delivery on the physical device during repeated connection outages.

## 21. References and Acknowledgments

- [Chapter 12, Baby Monitor, Developing IoT Projects with ESP32, Second Edition](https://github.com/PacktPublishing/Developing-IoT-Projects-with-ESP32-2nd-edition/tree/3154dfb211a6b2e991d1bb5507613e78b7f42f7c/ch12/baby_monitor) inspired the application structure.
- [ESP-IDF](https://github.com/espressif/esp-idf) and [ESP RainMaker](https://github.com/espressif/esp-rainmaker) provide the device and cloud components.
- [Edge Impulse](https://studio.edgeimpulse.com/studio/1191901) provides the trained classifier and inference SDK. Project access may require authentication.
- [PlatformIO](https://platformio.org/), [Unity](https://github.com/ThrowTheSwitch/Unity), and [Cppcheck](https://cppcheck.sourceforge.io/) support builds and verification.
