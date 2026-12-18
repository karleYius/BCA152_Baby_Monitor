
<div align="center">

# 👶 ESP32-S3 Real-Time Baby Cry Monitoring System

### An ESP32-S3-Based Baby Cry Detection System Using Edge Impulse, FreeRTOS, and ESP RainMaker

Detect baby crying using on-device machine learning, with ESP RainMaker for remote monitoring and mobile notifications.

![Board](https://img.shields.io/badge/Board-ESP32--S3-red)
![Framework](https://img.shields.io/badge/Framework-ESP--IDF-blue)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green)
![Language](https://img.shields.io/badge/Language-C%2B%2B-blue)
![Build](https://img.shields.io/badge/Build-PlatformIO-orange)
![ML](https://img.shields.io/badge/ML-Edge%20Impulse-purple)
![IoT](https://img.shields.io/badge/IoT-ESP%20RainMaker-brightgreen)

</div>

---

## Project Overview

The **ESP32-S3 Real-Time Baby Cry Monitoring System** is an embedded IoT project designed to detect possible baby crying through audio classification.

It uses an ESP32-S3 DevKit V1 and an INMP441 digital microphone to capture surrounding sounds. The audio is processed locally using a trained Edge Impulse model that classifies sounds into two categories: **crying** and **noise**.

The firmware uses FreeRTOS to manage audio capture, machine learning inference, event processing, and network communication. It also integrates ESP RainMaker for remote monitoring and mobile notifications.

The main goal of this project is to demonstrate how machine learning, real-time processing, and IoT technologies can work together in an embedded system.



----
## Features

- **Real-Time Audio Monitoring** – Captures surrounding sounds using the INMP441 microphone.
- **Baby Cry Detection** – Classifies audio as crying or noise using Edge Impulse.
- **On-Device Processing** – Runs machine learning inference directly on the ESP32-S3.
- **FreeRTOS Multitasking** – Separates audio processing, classification, and communication tasks.
- **Crying Confirmation** – Uses consecutive confidence results to reduce false detections.
- **ESP RainMaker Integration** – Provides remote device monitoring and status updates.
- **Push Notifications** – Sends alerts when a crying event is confirmed.
- **Wi-Fi Connectivity** – Connects to the internet for cloud communication.
- **Serial Monitoring** – Displays classification confidence, inference time, and detection status.
- **Memory Monitoring** – Provides runtime memory and task stack information.
- **Automated Testing** – Includes unit tests and firmware verification.

---
## Learning Objectives

This project aims to apply the following concepts:

1. Use FreeRTOS in an embedded real-time application.
2. Connect and configure an I2S digital microphone.
3. Integrate an Edge Impulse machine learning model into ESP32-S3 firmware.
4. Process audio data directly on the microcontroller.
5. Implement task synchronization and data handling.
6. Develop crying detection and notification logic.
7. Connect an ESP32-S3 device to Wi-Fi and ESP RainMaker.
8. Perform firmware testing, debugging, and verification.
9. Identify the limitations of machine learning in actual environments.

---
## System Architecture

The system uses an edge-processing approach. Audio is captured through the INMP441 microphone and processed directly by the ESP32-S3 using the Edge Impulse model.

The general process is:

1. The INMP441 microphone captures surrounding audio.
2. The ESP32-S3 collects the audio samples through I2S.
3. The captured audio is stored in a buffer.
4. Edge Impulse processes the audio using a spectrogram.
5. The classifier identifies the sound as crying or noise.
6. The detection logic checks whether the crying condition is confirmed.
7. The result is displayed through the Serial Monitor and reported to ESP RainMaker.

### System Flow

```mermaid
flowchart LR
    A[Surrounding Audio] --> B[INMP441 Microphone]
    B --> C[ESP32-S3 Audio Capture]
    C --> D[Audio Buffer<br/>16 kHz Mono]
    D --> E[Edge Impulse<br/>Spectrogram]
    E --> F[CNN Classifier<br/>Crying / Noise]
    F --> G{Detection Logic}

    G --> H[Serial Monitor]
    G --> I[ESP RainMaker]
    I --> J[Mobile App]
    J --> K[Push Notification]
```

> [!IMPORTANT]
> **Local Audio Processing**
>
> Audio classification is performed directly on the ESP32-S3. An internet connection is only required for ESP RainMaker communication and remote notifications.
---


## FreeRTOS Architecture

The project uses FreeRTOS to organize the different operations of the system. The application is divided into separate modules, with each component handling a specific responsibility.

| Component | Responsibility |
|---|---|
| `AppAudio` | Initializes the microphone and captures audio through I2S. |
| `AppML` | Processes audio and runs Edge Impulse inference. |
| `AppEvents` | Handles crying detection, state changes, and notification rules. |
| `AppRmaker` | Manages ESP RainMaker communication and device status. |
| `AppMem` | Handles memory monitoring and diagnostics. |
| `main.cpp` | Initializes the application and coordinates the main components. |

### Module Overview

```mermaid
flowchart LR
    A["main.cpp<br/>Application Initialization"]
    B["AppAudio<br/>Audio Capture"]
    C["AppML<br/>Machine Learning"]
    D["AppEvents<br/>Detection Logic"]
    E["AppRmaker<br/>Cloud Communication"]
    F["AppMem<br/>Memory Diagnostics"]

    A --> B
    B --> C
    C --> D
    D --> E
    A --> F
```

> [!NOTE]
> **Modular Design**
>
> Each component handles a specific responsibility, making the firmware easier to organize, maintain, and test.
---


### Actual Hardware Setup

<p align="center">
  <img width="750" alt="ESP32-S3 baby cry monitoring system hardware setup" src="https://github.com/user-attachments/assets/e09bb830-6841-45e8-aad2-a087339fe7eb" />
</p>

<p align="center">
  <em>Actual hardware setup of the baby cry monitoring system.</em>
</p>


## Hardware Components

The project uses an ESP32-S3 development board and an INMP441 digital microphone to capture audio for baby cry detection.

| Component | Quantity | Purpose |
|---|---:|---|
| ESP32-S3 DevKit V1 | 1 | Main microcontroller and processing unit |
| INMP441 I2S Microphone | 1 | Captures surrounding audio |
| Jumper Wires | As needed | Connects the microphone to the ESP32-S3 |
| USB Cable | 1 | Provides power and supports firmware uploading and serial monitoring |
| Laptop / Computer | 1 | Used for firmware development, uploading, and monitoring |
| Wi-Fi Network | 1 | Provides internet connectivity for ESP RainMaker |
| Smartphone | 1 | Used for remote monitoring and receiving notifications |

> [!NOTE]
> **Hardware Setup**
>
> This project uses a physical ESP32-S3 DevKit V1 and INMP441 microphone instead of the specialized ESP32-S3-BOX hardware.

---
## Pin Configuration

The INMP441 microphone connects to the ESP32-S3 through the I2S digital audio interface.

| INMP441 Pin | ESP32-S3 Pin | Description |
|---|---|---|
| VDD | 3V3 | Power supply |
| GND | GND | Ground connection |
| SCK / BCLK | GPIO 4 | I2S bit clock |
| WS / LRCL | GPIO 5 | I2S word select |
| SD / DOUT | GPIO 6 | Microphone data output |
| L/R | GND | Selects the left audio channel |

> [!IMPORTANT]
> **Microphone Power and Channel**
>
> The INMP441 operates using a 3.3V supply. Its L/R pin is connected to GND because the firmware uses the left audio channel.

---

## Task Design

The application performs several operations to detect possible baby crying and report confirmed events. Each operation handles a specific part of the system's workflow.

| Operation | Description |
|---|---|
| Audio Acquisition | Captures audio samples from the INMP441 microphone through I2S. |
| Machine Learning Inference | Processes the captured audio and classifies it as crying or noise using Edge Impulse. |
| Event Evaluation | Evaluates classification confidence and applies crying confirmation and clearance rules. |
| Cloud Communication | Updates ESP RainMaker with the device status and handles eligible notifications. |
| Memory Diagnostics | Monitors memory usage and provides runtime diagnostic information. |


### Processing Sequence

```mermaid
flowchart LR
    A["Audio Acquisition"] --> B["ML Inference"]
    B --> C["Event Evaluation"]
    C --> D["Crying State Update"]
    D --> E["RainMaker Reporting"]
```

---


## Inter-Task Communication

The application components coordinate the processing of audio data and classification results. The output of one processing stage is used by the next component to continue the detection workflow.

### Data Exchange

| Source | Information Passed | Destination |
|---|---|---|
| `AppAudio` | Captured audio samples | `AppML` |
| `AppML` | Classification results and confidence scores | `AppEvents` |
| `AppEvents` | Updated crying detection state and event information | `AppRmaker` |
| `AppMem` | Memory and runtime diagnostic information | Serial Monitor |

> [!NOTE]
> **Component Coordination**
>
> The components work together to process audio, evaluate detection results, update the crying state, and report confirmed events through ESP RainMaker.

---

## State Machine

The baby cry detection system uses two primary states to determine whether a crying event is currently confirmed.

| State | Description |
|---|---|
| `NOT CRYING` | No crying event is currently confirmed. |
| `CRYING CONFIRMED` | The system has detected sufficient consecutive high-confidence crying classifications. |

### Crying Detection Rules

| Parameter | Value |
|---|---|
| Activation Confidence | ≥ 80% |
| Required Positive Windows | 2 consecutive |
| Clearance Confidence | ≤ 40% |
| Required Negative Windows | 3 consecutive |
| Notification Cooldown | 120 seconds |

### State Transitions

```mermaid
flowchart LR
    A["NOT CRYING"] -->|"Crying confidence ≥ 80%<br/>2 consecutive windows"| B["CRYING CONFIRMED"]
    B -->|"Crying confidence ≤ 40%<br/>3 consecutive windows"| A
```

When crying is confirmed, the system updates its detection status and may send an ESP RainMaker notification.

> [!NOTE]
> **Detection Stability**
>
> Separate activation and clearance thresholds help prevent frequent state changes caused by fluctuating classification confidence. The notification cooldown also helps prevent repeated alerts within a short period.

---

## Repository Structure

The repository is organized into separate folders for the main application, Edge Impulse model, automated tests, and project configuration files.

```text
BCA152_Baby_Monitor/
├── main/
│   ├── main.cpp
│   ├── AppAudio.cpp
│   ├── AppAudio.hpp
│   ├── AppML.cpp
│   ├── AppML.hpp
│   ├── AppEvents.cpp
│   ├── AppEvents.hpp
│   ├── AppRmaker.cpp
│   ├── AppRmaker.hpp
│   ├── AppMem.cpp
│   ├── AppMem.hpp
│   ├── CMakeLists.txt
│   └── idf_component.yml
│
├── models/
│   └── ei/
│       ├── edge-impulse-sdk/
│       └── model-parameters/
│           └── tflite-model/
│
├── tests/
│   ├── host.cpp
│   ├── network.cpp
│   ├── rainmaker_host.cpp
│   ├── audio_faults.cpp
│   ├── ml_faults/
│   └── native/
│
├── check_build.py
├── platformio.ini
├── CMakeLists.txt
├── sdkconfig.defaults
├── partitions.csv
├── dependencies.lock
└── README.md
```

### Directory and File Description

| Directory / File | Description |
|---|---|
| `main/` | Contains the main application and its individual components. |
| `main.cpp` | Initializes and coordinates the application components. |
| `AppAudio` | Handles microphone initialization and audio capture. |
| `AppML` | Performs Edge Impulse machine learning inference. |
| `AppEvents` | Manages crying detection states and notification rules. |
| `AppRmaker` | Handles ESP RainMaker integration and cloud communication. |
| `AppMem` | Provides memory diagnostics. |
| `models/ei/` | Contains the Edge Impulse model, SDK, and model parameters. |
| `tests/` | Contains automated tests for application logic and component behavior. |
| `check_build.py` | Provides build verification support. |
| `platformio.ini` | Defines the PlatformIO project and build environment. |
| `CMakeLists.txt` | Contains ESP-IDF build configuration. |
| `sdkconfig.defaults` | Provides default ESP-IDF configuration settings. |
| `partitions.csv` | Defines the ESP32-S3 flash partition layout. |
| `dependencies.lock` | Records resolved project dependencies. |
| `README.md` | Contains project documentation and setup instructions. |

---

## Getting Started

### Prerequisites

Before building the project, make sure the following tools and hardware are available:

| Requirement | Purpose |
|---|---|
| Visual Studio Code | Code editing and project development |
| PlatformIO IDE | Project building and firmware uploading |
| ESP-IDF | Embedded development framework |
| Python | Required by the development toolchain |
| Git | Repository cloning and version control |
| ESP32-S3 and INMP441 | Microcontroller and audio input |
| USB Cable | Connecting the ESP32-S3 board to the computer |
| USB Serial Driver | Enables serial communication with the board |
| Wi-Fi Connection | Required for ESP RainMaker connectivity |
| Edge Impulse Studio (Optional) | Exploring or retraining the machine learning model |

### Cloning the Repository

Clone the project repository:

```powershell
git clone https://github.com/karleYius/BCA152_Baby_Monitor.git
```

Navigate to the project directory:

```powershell
cd BCA152_Baby_Monitor
```

### Edge Impulse Model Setup

This project uses a baby-cry detection model based on **Mandy Madongyi's Baby Cry Detector project** on [Edge Impulse Studio](https://studio.edgeimpulse.com/).

The exported model is already included in the repository, so users do not need to retrain or export it to run the existing firmware. Edge Impulse Studio is only needed if users want to explore, modify, or retrain the model.

### Hardware Setup

1. Connect the INMP441 microphone to the ESP32-S3 using the pin configuration provided in this README.
2. Connect the ESP32-S3 board to the computer using a USB cable.
3. Make sure the board is detected and its serial port is available.
4. Prepare a Wi-Fi connection for ESP RainMaker setup and cloud communication.

> [!IMPORTANT]
> **ESP RainMaker Provisioning**
>
> The device must be provisioned with valid Wi-Fi credentials and registered with ESP RainMaker before cloud monitoring and notifications can work. If the device already has valid saved credentials and provisioning data, ordinary firmware updates do not require provisioning again.


---

## Building the Project

The project uses PlatformIO to compile the ESP32-S3 firmware.

### Build the Firmware

Open the project folder in Visual Studio Code and run:

```powershell
pio run -e monitor
```

Alternatively, use the PlatformIO executable directly in PowerShell:

```powershell
$pio = "$HOME\.platformio\penv\Scripts\platformio.exe"
& $pio run -e monitor
```

### Upload the Firmware

Connect the ESP32-S3 board and identify its assigned COM port. Replace `COM9` with the correct port:

```powershell
pio run -e monitor -t upload --upload-port COM9
```

### Open the Serial Monitor

After uploading, open the serial monitor at 115200 baud:

```powershell
pio device monitor --port COM9 --baud 115200
```

### Expected Serial Output

The Serial Monitor displays audio classification results, inference time, and crying detection status.

```text
crying=83.59% | noise=16.41% | inference=574.56 ms | crying confirmed=YES
```

> [!WARNING]
> **Preserve Existing Device Configuration**
>
> Avoid erasing the entire flash or changing the partition layout unnecessarily. Doing so may remove saved ESP RainMaker provisioning data and other device configuration.

---

## Project Documentation

### ESP RainMaker Mobile Application

<p align="center">
  <img width="350" alt="ESP RainMaker mobile application interface" src="https://github.com/user-attachments/assets/b6371552-bc59-443a-a6ef-683941c9a66d" />
</p>

<p align="center">
  <em>Figure 1. ESP RainMaker mobile application interface.</em>
</p>

### Hardware and Application Testing

<p align="center">
  <img width="350" alt="ESP RainMaker application during baby sound testing" src="https://github.com/user-attachments/assets/7f9e8000-de86-4b73-bfe7-63135a81b3fa" />
</p>

<p align="center">
  <em>Figure 2. ESP RainMaker monitoring during baby sound testing.</em>
</p>

<p align="center">
  <img width="650" alt="Baby crying detected notification" src="https://github.com/user-attachments/assets/dff85a8b-aacc-4cb7-8170-d9d83ed44204" />
</p>

<p align="center">
  <em>Figure 3. Baby crying detection notification.</em>
</p>

### Serial Monitor

<p align="center">
  <img width="650" alt="ESP32-S3 serial monitor output" src="https://github.com/user-attachments/assets/a5431169-f803-4c70-b22e-f098b0c1c0ec" />
</p>

<p align="center">
  <em>Figure 4. Real-time audio classification and detection logs.</em>
</p>

### Edge Impulse Model

<p align="center">
  <img width="850" alt="Edge Impulse project and model configuration" src="https://github.com/user-attachments/assets/85f71e41-9c96-4784-9dc8-42a5c0280d79" />
</p>

<p align="center">
  <em>Figure 5. Edge Impulse model configuration.</em>
</p>


---

## Unit Testing

The project uses the Unity testing framework through PlatformIO to test the application logic and component behavior. Automated native tests run on the development computer without requiring the physical ESP32-S3 board.

### Running the Tests

Run the native test environment using:

```powershell
pio test -e native
```

### Test Coverage

The automated tests are organized into five test suites:

| Test Suite | Description |
|---|---|
| `test_audio` | Tests audio initialization, I2S handling, task creation failures, and audio buffer management. |
| `test_events` | Tests crying detection thresholds, state transitions, episode counting, and notification cooldown. |
| `test_ml` | Tests audio window validation, signed scaling, classification results, and classifier failure handling. |
| `test_network` | Tests Wi-Fi reconnection, monitoring data refresh, backoff behavior, and offline alert handling. |
| `test_rainmaker` | Tests monitoring parameter synchronization, MQTT reconnection, and monitoring report recovery. |

### Test Result Screenshot

<p align="center">
  <img width="850" alt="PlatformIO Unit Test Results" src="https://github.com/user-attachments/assets/7a08c842-3404-4447-97ca-f1073da59ad7" />
</p>

<p align="center">
  <em>Successful execution of all 20 unit test cases across the five test suites.</em>
</p>


> [!NOTE]
> **Test Environment**
>
> Native tests verify application logic and simulated component behavior on the development computer. They do not replace functional testing on the physical ESP32-S3 hardware.

---

## Static Code Analysis

Static code analysis was performed using Cppcheck through PlatformIO to identify potential code issues and style-related findings in the project.

### Running Static Analysis

Run Cppcheck using:

```powershell
pio check -e native
```

### Analysis Results

| Metric | Result |
|---|---|
| Static Analyzer | Cppcheck |
| Version | 2.1.2 |
| Environment | Native |
| High Severity Findings | 0 |
| Medium Severity Findings | 0 |
| Low Severity Findings | 19 |
| Main Component Findings | 15 |
| Test Component Findings | 4 |
| Analysis Status | **PASSED** |

### Static Analysis Screenshot

<p align="center">
  <img width="450" alt="Cppcheck Static Analysis Results" src="https://github.com/user-attachments/assets/e5db6caa-165f-4867-b073-72d46576e67e" />
</p>

<p align="center">
  <em>Figure: Cppcheck static analysis results.</em>
</p>

---


## Functional Verification

Functional verification was performed to evaluate the system's hardware operation, audio processing, machine learning inference, detection logic, and ESP RainMaker connectivity.

### Functional Test Results

| Test | Expected Result | Status |
|---|---|---|
| ESP32-S3 Boot | Application initializes successfully. | PASSED |
| INMP441 Microphone | Captures audio samples through I2S. | PASSED |
| Audio Logging | Displays audio peak and RMS values. | PASSED |
| Edge Impulse Inference | Produces crying and noise confidence values. | PASSED |
| Serial Diagnostics | Displays classification confidence and inference time. | PASSED |
| Crying State Transitions | Follows confirmation and clearance rules. | PASSED |
| Wi-Fi Connection | Connects to the configured network. | PASSED |
| ESP RainMaker MQTT | Establishes cloud connectivity. | PASSED |
| Monitoring Parameter | Reports the monitoring status. | PASSED |
| Crying Notification | Reports confirmed crying events. | PASSED |
| Background-Noise Rejection | Avoids false crying detections. | LIMITED |
| V2 Firmware Build | Compiles successfully. | PASSED |



### Machine Learning Verification

The Edge Impulse V2 model was tested using exported labeled samples and recordings from the physical INMP441 microphone.

> [!NOTE]
> **Successful Verification**
>
> Local audio classification and ESP RainMaker communication worked successfully.

> [!WARNING]
> **False Crying Detections**
>
> False detections occurred with loud or repetitive sounds, phone-speaker white noise, and repeated vocalizations.

### Verification Summary
The main hardware, audio processing, machine learning, detection, and cloud communication functions worked. However, background-noise rejection still needs improvement.

---

## Engineering Decisions

The following design decisions were made based on the project's hardware, processing requirements, and intended functionality.

| Design Decision | Reason |
|---|---|
| **ESP32-S3 Microcontroller** | Supports FreeRTOS, Wi-Fi, audio processing, and on-device machine learning. |
| **INMP441 Digital Microphone** | Uses I2S for direct digital audio capture without an external ADC. |
| **Edge Impulse** | Provides the trained audio classification model for detecting crying and noise. |
| **INT8 Quantization and EON Compiler** | Helps reduce model resource requirements for embedded inference. |
| **FreeRTOS** | Organizes audio processing, event handling, and network operations into concurrent tasks. |
| **Local Audio Classification** | Processes audio directly on the ESP32-S3 without sending raw audio to the cloud. |
| **ESP RainMaker** | Provides remote monitoring, device status updates, and mobile notifications. |
| **Hysteresis-Based Detection** | Uses consecutive confidence measurements to reduce reactions to isolated classification spikes. |
| **Modular Firmware Architecture** | Separates audio, machine learning, event handling, cloud communication, and memory diagnostics for easier maintenance and testing. |

---

## Limitations

- **False Detection:** Loud or repetitive sounds, white noise, and repeated vocalizations may trigger false crying detections.
- **Environmental Noise:** Background noise, microphone placement, volume, and distance may affect detection reliability.
- **Model Generalization:** The model may perform differently with unfamiliar sounds and recording environments.
- **Detection Delay:** Two consecutive high-confidence results are needed to confirm crying, which may delay or miss brief sounds.
- **State Clearance:** Three consecutive low-confidence results are needed to clear the crying state.
- **Internet Dependency:** Local classification works offline, but ESP RainMaker updates and notifications require Wi-Fi and internet access.
- **Prototype Reliability:** This project is for academic demonstration only. It is not a certified infant-monitoring device and cannot replace adult supervision.

---

## Future Improvements

The following improvements may be considered for future development:

- **Model Improvement:** Add more diverse baby-crying and background-noise samples to improve classification accuracy.
- **Noise Reduction:** Explore audio filtering techniques to reduce false detections.
- **Detection Logic:** Improve crying confirmation and clearance using rolling audio windows.
- **Model Evaluation:** Test with more independent recordings and real-world environments.
- **Connectivity:** Improve Wi-Fi reconnection and RainMaker communication reliability.
- **Long-Term Testing:** Evaluate system stability, memory usage, and performance during extended operation.

---

## References and Acknowledgments

### References

- [Espressif ESP-IDF Documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/)
- [ESP RainMaker Documentation](https://docs.rainmaker.espressif.com/)
- [Edge Impulse Documentation](https://docs.edgeimpulse.com/)
- [FreeRTOS Documentation](https://www.freertos.org/)
- [PlatformIO Documentation](https://docs.platformio.org/)
- [Project Repository](https://github.com/karleYius/BCA152_Baby_Monitor)

### Acknowledgments

Asst. Prof. Paul Rodolf P. Castor, M.Sc.

AI assistance (Claude, by Anthropic, and ChatGPT, by OpenAI) was used for setup guidance, code review, troubleshooting, and documentation drafting. The hardware implementation, testing, and results are my own.
