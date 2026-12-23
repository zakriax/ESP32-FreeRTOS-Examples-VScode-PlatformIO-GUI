# ESP32 FreeRTOS Examples – Visual Studio Code, PlatformIO & GUI

![ESP32 FreeRTOS Examples](assets/esp32-freertos-banner.png)

A comprehensive collection of ESP32-based FreeRTOS examples demonstrating real-time operating system concepts, task management, multitasking, task scheduling, inter-task communication, synchronization mechanisms, and embedded software development using PlatformIO and Visual Studio Code.

The repository contains 12 progressively structured examples, ranging from fundamental FreeRTOS synchronization mechanisms to an integrated industrial production-line controller.

Two development workflows are supported:

- **PlatformIO CLI:** Build, upload, monitor, and clean individual examples using PowerShell or the Visual Studio Code integrated terminal.
- **Graphical User Interface:** Use the custom PowerShell-based WPF application to manage individual examples or perform batch operations through an interactive interface.

---

## Table of Contents

1. [Features](#features)
2. [Hardware and Software Requirements](#hardware-and-software-requirements)
3. [Repository Structure](#repository-structure)
4. [Installation and Setup](#installation-and-setup)
5. [PlatformIO Configuration](#platformio-configuration)
6. [Running Examples Using PlatformIO CLI](#running-examples-using-platformio-cli)
7. [Running Examples Using the GUI](#running-examples-using-the-gui)
8. [Available Examples](#available-examples)
9. [Hardware and Simulation Notes](#hardware-and-simulation-notes)
10. [Troubleshooting](#troubleshooting)
11. [License](#license)
12. [Support This Project](#support-this-project)
13. [Author](#author)


---

## Features

### FreeRTOS Concepts

- Task creation, management, priorities, and scheduling.
- Dual-core task execution and processor affinity.
- Inter-task communication and producer-consumer architecture.
- Mutexes and shared-resource protection.
- Binary and counting semaphores.
- FreeRTOS queues and queue sets.
- Direct-to-task notifications.
- Event groups and task synchronization.
- Software timers and periodic task execution.
- GPIO interrupt handling and deferred interrupt processing.
- Stream buffers and message buffers.
- Atomic state management and critical-section protection.
- Sensor monitoring, fault detection, and emergency handling.

### Development and Build Environment

- ESP32 development using the Arduino framework.
- PlatformIO project and build-system integration.
- Visual Studio Code development environment.
- Independent build environments for all 12 examples.
- Centralized project configuration.
- Individual and batch build operations.
- Firmware upload and serial monitoring.

### Custom GUI Application

The repository includes a custom Windows GUI utility implemented using PowerShell and Windows Presentation Foundation (WPF).

Features include:

- Interactive selection and search of all 12 examples.
- Individual build and upload operations.
- Upload and automatic serial-monitor launch.
- Standalone serial-monitor access.
- Individual and batch cleaning operations.
- Sequential build-all functionality.
- Configurable continuation after build failures.
- COM-port detection and selection.
- Live build output display.
- Build status and error/warning tracking.
- RAM and Flash usage visualization.
- Build progress and elapsed-time tracking.
- Build log copying and saving.
- Opening the repository directly in Visual Studio Code.
- Persistent GUI settings and example status.
- Keyboard shortcuts for frequently used operations.
- Process termination through the Stop control.

---

## Hardware and Software Requirements

### Hardware

| Component | Requirement |
|---|---|
| Development board | ESP32 development board |
| Target configuration | ESP32 Dev Module |
| USB connection | USB cable supporting data transfer |
| Computer | Windows-based PC for the documented GUI workflow |

### Software

| Software | Purpose |
|---|---|
| Windows 10/11 | Operating system for the documented GUI workflow |
| Windows PowerShell 5.1 or later | GUI application execution |
| PlatformIO Core | Project build and upload system |
| Visual Studio Code | Source-code editor (optional) |
| PlatformIO IDE | VS Code integration and PlatformIO Core installation option |
| Arduino Framework | ESP32 application framework |
| USB-to-Serial Driver | ESP32 communication, if required |

Common USB-to-serial drivers include CP210x and CH340, depending on the ESP32 development board.

**PlatformIO PATH requirement:**

PlatformIO Core must be installed, and the `pio` command must be available in the system PATH.

The typical PlatformIO Core executable directory is:

```text
%USERPROFILE%\.platformio\penv\Scripts
```

To verify the installation:

```powershell
pio --version
```

If the command is not recognized, add the directory above to your PATH and reopen PowerShell.

**Note:** PlatformIO Core is required for both CLI and GUI workflows. Visual Studio Code and its PlatformIO IDE extension are optional; the CLI can be used directly from PowerShell.

---

## Repository Structure

```text
ESP32-FreeRTOS-Examples-VScode-PlatformIO-GUI/
│
├── .vscode/
│   └── extensions.json
│
├── include/
│
├── lib/
│
├── src/
│   ├── Example_01/
│   │   └── main.cpp
│   ├── Example_02/
│   │   └── main.cpp
│   ├── Example_03/
│   │   └── main.cpp
│   ├── Example_04/
│   │   └── main.cpp
│   ├── Example_05/
│   │   └── main.cpp
│   ├── Example_06/
│   │   └── main.cpp
│   ├── Example_07/
│   │   └── main.cpp
│   ├── Example_08/
│   │   └── main.cpp
│   ├── Example_09/
│   │   └── main.cpp
│   ├── Example_10/
│   │   └── main.cpp
│   ├── Example_11/
│   │   └── main.cpp
│   └── Example_12/
│       └── main.cpp
│
├── test/
│
├── build.ps1
├── platformio.ini
├── .gitignore
├── LICENSE
└── README.md
```

Each example is maintained in its own directory and has an independent PlatformIO build environment.

The `build.ps1` script provides the graphical interface for managing all examples.

---

## Installation and Setup

### 1. Install Visual Studio Code (Optional)

Download and install Visual Studio Code:

https://code.visualstudio.com/

### 2. Install PlatformIO IDE (Optional)

If you prefer using Visual Studio Code:

1. Open Visual Studio Code.
2. Navigate to Extensions.
3. Search for **PlatformIO IDE**.
4. Install the extension.
5. Restart Visual Studio Code if required.

The PlatformIO IDE extension provides PlatformIO Core integration. Alternatively, PlatformIO Core can be installed and used independently from PowerShell.

### 3. Clone the Repository

Open PowerShell and execute:

```powershell
git clone https://github.com/zakriax/ESP32-FreeRTOS-Examples-VScode-PlatformIO-GUI.git
```

Navigate to the repository:

```powershell
cd ESP32-FreeRTOS-Examples-VScode-PlatformIO-GUI
```

Alternatively, open the cloned repository directly in Visual Studio Code.

### 4. Verify PlatformIO Installation

Execute:

```powershell
pio --version
```

If the command is not recognized, verify the PlatformIO Core installation and PATH configuration.

### 5. Initialize the Project

Open the repository in Visual Studio Code or navigate to its directory using PowerShell.

PlatformIO downloads the required ESP32 platform, toolchain, and framework dependencies when the first build is performed.

---

## PlatformIO Configuration

The `platformio.ini` file defines the common development configuration and 12 independent environments.

### Common Configuration

```ini
[platformio]
default_envs = example_01

[env]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
```

### Independent Build Environments

Each environment selects one example using `build_src_filter`.

| Environment | Source Directory |
|---|---|
| example_01 | Example_01 |
| example_02 | Example_02 |
| example_03 | Example_03 |
| example_04 | Example_04 |
| example_05 | Example_05 |
| example_06 | Example_06 |
| example_07 | Example_07 |
| example_08 | Example_08 |
| example_09 | Example_09 |
| example_10 | Example_10 |
| example_11 | Example_11 |
| example_12 | Example_12 |

For example:

```ini
[env:example_01]
build_src_filter = -<*> +<Example_01/>
```

This configuration ensures that only the source files belonging to the selected example are included in its build.

The default environment is `example_01`, so running `pio run` without specifying an environment builds Example 01.

---

## Running Examples Using PlatformIO CLI

All examples can be managed directly through PowerShell or the Visual Studio Code integrated terminal.

### 1. Build an Example

The general command format is:

```powershell
pio run -e example_XX
```

Build Example 01:

```powershell
pio run -e example_01
```

Build Example 05:

```powershell
pio run -e example_05
```

Build Example 12:

```powershell
pio run -e example_12
```

Replace `example_XX` with the corresponding environment name to build any of the 12 examples.

### 2. Upload Firmware to ESP32

Connect the ESP32 development board through USB.

Upload Example 01:

```powershell
pio run -e example_01 -t upload
```

Upload Example 05:

```powershell
pio run -e example_05 -t upload
```

Upload Example 12:

```powershell
pio run -e example_12 -t upload
```

### 3. Specify a COM Port

If automatic serial-port detection does not select the correct port, specify it manually:

```powershell
pio run -e example_01 -t upload --upload-port COM3
```

Replace `COM3` with the actual serial port assigned to your ESP32.

### 4. Open Serial Monitor

Start the serial monitor for Example 01:

```powershell
pio device monitor -e example_01
```

The configured serial baud rate is 115200.

To exit the serial monitor, press:

```text
Ctrl + C
```

### 5. Build and Upload an Example

Build and upload can be performed in a single command:

```powershell
pio run -e example_01 -t upload
```

### 6. Clean Build Files

Clean the build artifacts of an individual example:

```powershell
pio run -e example_01 -t clean
```

### 7. Build All Examples

To build all 12 examples individually, execute the following commands sequentially:

```powershell
pio run -e example_01
pio run -e example_02
pio run -e example_03
pio run -e example_04
pio run -e example_05
pio run -e example_06
pio run -e example_07
pio run -e example_08
pio run -e example_09
pio run -e example_10
pio run -e example_11
pio run -e example_12
```

Each command builds its corresponding environment and source directory. These are individual sequential builds rather than a single PlatformIO batch command.

---

## Running Examples Using the GUI

The repository includes `build.ps1`, a custom Windows GUI application developed using PowerShell and Windows Presentation Foundation (WPF).

It provides a centralized interface for building, uploading, monitoring, and cleaning the 12 ESP32 FreeRTOS examples without manually entering PlatformIO commands.

### Requirements

- Windows 10 or 11 with Windows PowerShell 5.1 or later.
- PlatformIO Core, with `pio` available in your PATH.
- An ESP32 board and a USB data cable for uploading and monitoring.
- The USB driver for your board, if Windows does not detect it (often CP210x or CH340).
- Visual Studio Code is optional.

### 1. Launch the GUI

Keep `build.ps1` in the project root, next to `platformio.ini`.

Open PowerShell in the repository directory and execute:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

Alternatively, from an existing PowerShell session in the repository root:

```powershell
.\build.ps1
```

The environments in `platformio.ini` must be named `example_01` through `example_12`.

### 2. Select an Example

1. Select an example from the list.
2. Alternatively, type in the search box to find an example.
3. The selected example and its corresponding PlatformIO environment are displayed in the interface.

### 3. Basic Workflow

1. Select the required example.
2. Click **Build** and wait for the result in the log.
3. Connect the ESP32 development board.
4. Select its serial port or leave it on **Auto**.
5. Click **Refresh Ports** if the required port is not listed.
6. Click **Upload** or **Upload and Monitor** to deploy the firmware.

### 4. Available GUI Operations

| Button | Description |
|---|---|
| Build | Compiles the selected example. |
| Upload | Builds and flashes the selected example. |
| Upload and Monitor | Uploads the firmware and opens the serial monitor if successful. |
| Serial Monitor | Opens the monitor in a new PowerShell window. |
| Build All | Builds all 12 examples sequentially. |
| Clean | Removes build files for the selected example. |
| Clean All | Removes build files for all 12 examples. |
| Stop | Cancels the running operation. |
| Refresh Ports | Detects available serial COM ports. |
| Open in VS Code | Opens the project in Visual Studio Code; requires `code` in PATH. |
| Open Folder | Opens the project directory. |
| Copy | Copies the displayed build output. |
| Save Log | Saves the displayed output to a log file. |
| Clear | Clears the output panel. |

**Build All** and **Clean All** stop at the first failure unless **Continue After Failures** is enabled.

### 5. Serial Port Selection

The GUI detects available COM ports.

1. Connect the ESP32 through USB.
2. Click **Refresh Ports**.
3. Select the appropriate COM port.
4. Start the Upload or Upload and Monitor operation.

The **Auto** option can be used when explicit port selection is unnecessary.

### 6. Build Progress and Resource Monitoring

During build operations, the GUI displays:

- Current example and operation status.
- Overall build progress.
- Individual example results.
- Error and warning counts.
- RAM usage.
- Flash usage.
- Elapsed execution time.

### 7. Output and Build Logs

The output panel displays live PlatformIO build and upload information.

Additional functionality includes:

- Copying the displayed output.
- Saving output to a log file.
- Clearing previous output.
- Viewing error and warning information.

### 8. Keyboard Shortcuts

| Keys | Action |
|---|---|
| Ctrl + B | Build selected example |
| Ctrl + U | Upload selected example |
| Ctrl + M | Open serial monitor |
| Ctrl + L | Clear log |
| Esc | Stop active operation |

### 9. Files and Saved Data

PlatformIO stores build output in the following directory by default:

```text
.pio\build\example_XX\
```

The GUI stores the last selected example, serial port, and example statuses in:

```text
%LOCALAPPDATA%\esp32_freertos_gui.json
```

The settings are saved when the GUI window closes.

**Status information:** Example statuses represent the last operations performed through this GUI. They do not automatically update when source code is edited or builds are performed outside the GUI.

To reset the saved GUI settings and statuses, close the application and delete:

```text
%LOCALAPPDATA%\esp32_freertos_gui.json
```

**Interrupted uploads:** If an upload is stopped partway through, run the upload operation again before using the board.

---

## Available Examples

The repository contains 12 examples demonstrating different FreeRTOS concepts and their practical application in embedded systems.

### Example 01: Industrial Production Line with Emergency Shutdown

Demonstrates an ESP32-based industrial production-line simulation using FreeRTOS tasks, dual-core execution, inter-task communication, counting and binary semaphores, mutex synchronization, and GPIO interrupt handling for emergency shutdown.

**Key Concepts:**

- Dual-core task execution.
- Producer-consumer architecture.
- FreeRTOS queues.
- Binary and counting semaphores.
- Mutex synchronization.
- GPIO interrupt handling.
- Software emergency shutdown.

### Example 02: Mutex-Based Shared Resource Protection

Demonstrates FreeRTOS mutex synchronization on ESP32 using concurrent production and monitoring tasks to protect shared data, prevent race conditions, and ensure consistent access to a shared counter across both processor cores.

**Key Concepts:**

- Mutex synchronization.
- Shared-resource protection.
- Race-condition prevention.
- Concurrent task execution.
- Dual-core task scheduling.

### Example 03: Dual-Core Production and Inventory Management

Demonstrates an ESP32-based production and inventory management system using dual-core FreeRTOS tasks, mutex-based synchronization, shared data protection, concurrent production and shipping operations, inventory capacity management, and periodic production monitoring.

**Key Concepts:**

- Dual-core multitasking.
- Shared data management.
- Mutex-based synchronization.
- Production and shipping tasks.
- Inventory capacity management.
- Periodic monitoring.

### Example 04: Multi-Source Machine Monitoring Using Queue Sets

Demonstrates an ESP32-based machine-monitoring system using FreeRTOS tasks, multiple queues, queue sets, inter-task communication, and mutex-based synchronization to process temperature, pressure, and emergency messages.

**Key Concepts:**

- Multiple producer tasks.
- FreeRTOS queues.
- Queue sets.
- Inter-task communication.
- Sensor monitoring.
- Mutex synchronization.

### Example 05: Inter-Task Communication Using Task Notifications

Demonstrates direct communication between ESP32 FreeRTOS tasks using task notifications to transfer temperature readings, process sensor data, detect high-temperature conditions, and coordinate execution across both processor cores.

**Key Concepts:**

- Direct-to-task notifications.
- Inter-task communication.
- Sensor-data processing.
- Task synchronization.
- Dual-core execution.

### Example 06: Multi-Source Machine Monitoring Using a Shared Queue

Demonstrates an ESP32-based machine-monitoring system using FreeRTOS tasks, a shared message queue, producer-consumer architecture, front-of-queue emergency message insertion, inter-task communication, and mutex-based synchronization.

**Key Concepts:**

- Shared message queues.
- Producer-consumer architecture.
- Multiple producer tasks.
- Front-of-queue message insertion.
- Mutex synchronization.
- Inter-task communication.

Emergency messages are inserted at the front of the shared queue. This affects queue retrieval order but does not guarantee immediate processing or interrupt a message already being processed.

### Example 07: Machine Startup Coordination Using Event Groups

Demonstrates coordinated machine startup on ESP32 using FreeRTOS event groups, multiple subsystem initialization tasks, event-bit synchronization, and dual-core task execution to ensure all required subsystems are ready before startup.

**Key Concepts:**

- Event groups.
- Event-bit synchronization.
- Multiple subsystem initialization tasks.
- Task coordination.
- Dual-core execution.

### Example 08: Industrial Machine Monitoring and Emergency Shutdown

Demonstrates an integrated ESP32 industrial monitoring system using FreeRTOS tasks, software timers, task notifications, message queues, semaphores, mutex synchronization, atomic machine-state management, sensor threshold monitoring, warning management, and GPIO-based emergency event handling.

**Key Concepts:**

- Integrated FreeRTOS task management.
- Software timers.
- Task notifications.
- Message queues.
- Semaphores and mutexes.
- Sensor threshold monitoring.
- Atomic state management.
- Software emergency handling.

### Example 09: Interrupt-Driven Emergency Shutdown Using Task Notifications

Demonstrates GPIO interrupt handling on ESP32 using FreeRTOS task notifications for ISR-to-task communication, deferred emergency processing, software emergency-state management, and fault reporting.

**Key Concepts:**

- GPIO interrupts.
- ISR-to-task communication.
- Direct task notifications.
- Deferred interrupt processing.
- Emergency event handling.

### Example 10: UART Communication Using FreeRTOS Stream Buffers

Demonstrates UART communication on ESP32 using FreeRTOS stream buffers, producer-consumer architecture, inter-task byte-stream transfer, message framing, and newline-based message reconstruction.

**Key Concepts:**

- UART communication.
- FreeRTOS stream buffers.
- Producer-consumer architecture.
- Byte-stream communication.
- Message framing.
- Newline-based message reconstruction.

### Example 11: Dual-Core Sensor Monitoring with Queue and Semaphore Synchronization

Demonstrates an ESP32 dual-core monitoring system using FreeRTOS tasks, queue-based inter-task communication, mutex-protected shared data, binary semaphores, GPIO interrupt handling, button debouncing, and external LED control.

**Key Concepts:**

- Dual-core task execution.
- Sensor-data acquisition.
- FreeRTOS queues.
- Binary semaphores.
- Mutex synchronization.
- GPIO interrupts.
- Button debouncing.
- External LED control.

### Example 12: Industrial Production-Line Controller

Demonstrates an integrated ESP32 industrial control system using FreeRTOS multitasking, dual-core execution, queue sets, software timers, event groups, task notifications, synchronization mechanisms, UART command processing, sensor monitoring, object detection, motor control, fault management, telemetry, and system diagnostics.

**Key Concepts:**

- Integrated industrial control architecture.
- Dual-core task scheduling.
- FreeRTOS queue sets.
- Software timers and event groups.
- Task notifications and synchronization.
- UART command processing.
- Sensor monitoring and fault management.
- Object detection.
- Motor and output control.
- Telemetry and system diagnostics.

---

## Hardware and Simulation Notes

- The examples target the ESP32 Dev Module configuration.
- Some examples use simulated sensor readings to demonstrate FreeRTOS functionality without requiring external sensor hardware.
- Examples that use GPIO inputs or outputs may require suitable external connections.
- UART loopback testing in Example 10 requires connecting UART TX (GPIO17) to UART RX (GPIO16), or using an external UART sender.
- Example 12 supports simulated sensor inputs by default, with optional ADC-based input handling.
- Example 01's emergency handling is software-based. It stops new production activity but does not necessarily interrupt an item already being processed.
- Example 06 inserts emergency messages at the front of its shared queue, but this does not guarantee immediate processing.
- Example 09 demonstrates software emergency-state handling and fault reporting rather than a certified physical shutdown mechanism.
- Software emergency-shutdown demonstrations are educational implementations and are not substitutes for certified, safety-rated industrial emergency-stop systems.
- The examples demonstrate individual RTOS concepts and are intended for learning, experimentation, and further development.

**Hardware validation:** The documented functionality should not be interpreted as proof that all 12 examples have been physically tested on ESP32 hardware. Refer to individual test results and hardware-validation records where available.

---

## Troubleshooting

### General PlatformIO Issues

| Problem | Solution |
|---|---|
| `pio` command is not recognized | Add `%USERPROFILE%\.platformio\penv\Scripts` to PATH and reopen PowerShell. |
| PlatformIO build environment issues | Verify the `platformio.ini` configuration and selected environment. |
| Build artifacts need to be regenerated | Clean the selected environment and rebuild. |

### GUI Issues

| Problem | Solution |
|---|---|
| `platformio.ini was not found` | Move `build.ps1` to the project root, next to `platformio.ini`. |
| `PlatformIO CLI was not found` | Add `pio` to PATH and reopen PowerShell. |
| Windows blocks the script | Run `Unblock-File .\build.ps1` from the repository directory. |
| GUI cannot find the project | Verify that `build.ps1` is located in the repository root. |
| Open in VS Code does not work | Ensure the VS Code `code` command is available in PATH. |

To unblock the script:

```powershell
Unblock-File .\build.ps1
```

### ESP32 Connection and Upload Issues

| Problem | Solution |
|---|---|
| Port is busy during upload | Close the serial monitor and any other application using the serial port. |
| Failed to connect during upload | Hold the ESP32 BOOT button while the upload connects. |
| Board is not listed | Try another USB data cable or install the appropriate USB-to-serial driver. |
| Upload stops unexpectedly | Run the upload operation again before using the board. |

In the serial monitor, press **Ctrl + C** to exit.

### Clean and Rebuild

Clean the selected environment and rebuild:

```powershell
pio run -e example_01 -t clean
pio run -e example_01
```

Replace `example_01` with the relevant environment.

---

## License

Copyright (c) 2026 Syed Zakria Ibrahim

This project is licensed under the **PolyForm Noncommercial License 1.0.0**.

See the [LICENSE](LICENSE) file in this repository for the complete license terms, conditions, and permitted uses.

The official license is also available at:

https://polyformproject.org/licenses/noncommercial/1.0.0

---

## Support This Project

If you find these ESP32 FreeRTOS examples useful, consider giving the repository a star ⭐ on GitHub.

Your feedback, suggestions, bug reports, and contributions are always welcome. They help improve the examples, enhance the documentation, and guide future development.

If you have ideas for additional FreeRTOS examples, improvements, or new features, feel free to get in touch.

**Contact:** zakria.ibrahim.official@gmail.com

Your interest, feedback, and support are greatly appreciated!

---

## Author

**Syed Zakria Ibrahim**  
*Software Engineer | Embedded Systems & Digital Design*

**Experience**  
*3+ Years of Professional Engineering Experience*

**Technical Expertise**  
*Embedded Systems | Firmware Development | System-on-Chip (SoC) Architecture & Design | Linux Kernel & Device Driver Development | FPGA & RTL Design | Computer Networking | Hardware–Software Co-Design & Integration*

**Education**  
*B.Sc. in Electrical Engineering, University of Engineering and Technology (UET), Lahore - 2023*

**GitHub:** [zakriax](https://github.com/zakriax)  
**LinkedIn:** [Syed Zakria Ibrahim](https://www.linkedin.com/in/syed-zakria-ibrahim-b36b42195/)  
**Email:** [zakria.ibrahim.official@gmail.com](mailto:zakria.ibrahim.official@gmail.com)