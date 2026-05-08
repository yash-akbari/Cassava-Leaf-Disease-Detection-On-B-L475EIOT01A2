# Research Project: Cassava Leaf Disease Classification on Edge AI

This repository contains the source code for a research project benchmarking Deep Learning models on resource-constrained microcontrollers. It specifically evaluates classification accuracy, inference latency, and energy efficiency using the **STM32L475 (B-L475E-IOT01A2)** Discovery kit.

## 1. Project Overview & Research Goals
The project compares two model architectures—**Custom CNN** and **MCUNet**—on a 5-class classification task (CBB, CBSD, CGM, CMD, Healthy). The research focuses on:
*   **Connectivity**: Live IoT edge nodes that transmit real-time classification results to a cloud dashboard.
*   **Accuracy Validation**: Automated hardware-in-the-loop (HIL) testing against labeled datasets.
*   **Power Efficiency**: Precise energy profiling using deterministic workloads and low-power state transitions.

---

## 2. Directory Structure

| Folder | Purpose | Key Peripherals |
| :--- | :--- | :--- |
| **`CustomCNN/`** | Live Node with Custom CNN model. Uploads real-time results to IoT dashboard. | WiFi (SPI3), UART1 |
| **`MCUNET/`** | Live Node with MCUNet model. Uploads real-time results to IoT dashboard. | WiFi (SPI3), UART1 |
| **`CustomCNNPowerMeasurement.../`** | Benchmarking project for Custom CNN power profiling. | UART1 (Debug) |
| **`MCUNETPowerMeasurement.../`** | Benchmarking project for MCUNet power profiling. | UART1 (Debug) |
| **`Inference RunnerScript/`** | Python toolsuite for HIL validation and data preparation. | UART/Serial |

---

## 3. Detailed Technical Analysis

### A. WiFi & IoT Implementation (`Core/Src/wifi.c`)
The board uses an **Inventek eS-WiFi module (ISM43362-M3G-L44)**. Communication is handled via a custom driver communicating over **SPI3**.
*   **AT-Command Protocol**: The driver wraps Inventek AT commands (e.g., `C1` for SSID, `C2` for Passphrase, `C0` for Join) into C functions. 
*   **16-bit Alignment & Padding**: The module's SPI interface requires 16-bit aligned data. The driver (`WIFI_SPI_Transmit/Receive`) automatically handles byte padding using filler characters (defined as `WIFI_TX_PADDING`) to ensure frame integrity.
*   **Cloud Integration**: After every inference in the Live Node projects, the `aiValidation_ST_AI.c` script triggers an HTTP GET request to `iot.pixelweb.in`. The payload includes classification confidences, latency in milliseconds, and the exact CPU cycles consumed.

### B. Power Measurement Methodology
The power measurement variants are designed to isolate model execution energy.
*   **Input Data**: Both MCUNet and Custom CNN benchmarking projects use the shared dataset found in **`Core/Inc/mcu_test_images.h`**. This header contains 20 static test images as `const uint8_t` arrays, ensuring a perfectly repeatable workload across all test runs.
*   **Workload Execution**: The firmware executes exactly 20 inferences without waiting for serial commands.
*   **Deep Sleep Transition**: Immediately after the 20th inference, the MCU executes `HAL_PWR_EnterSTOPMode(PWR_MAINREGULATOR_ON, PWR_STOPENTRY_WFI)`. This sharp drop in current from **Active (80MHz)** to **STOP Mode** allows researchers to easily measure the energy delta and calculate **mJ-per-inference**.

### C. Host-Side Toolsuite (`Inference RunnerScript/`)
A Python environment for managing the hardware-in-the-loop (HIL) workflow:
*   **`labelCreation.py`**: A preprocessing script that splits the original dataset (15% test split), resizes images to 48x48, and generates `validation_images.csv` (pixels) and `validation_labels.csv` (one-hot ground truth).
*   **`validate_airunner.py`**: Uses the `stm_ai_runner` module to query the board over serial. It verifies the model's topology, I/O tensor shapes, and executes dummy inferences to verify system stability.
*   **`validate_with_dataset.py`**: The primary HIL accuracy script. It:
    1.  Loads test images from the CSV.
    2.  Performs **fixed-point quantization** to `int8` (`val / 0.0039 + (-128)`).
    3.  Transmits data to the board, receives the prediction, and calculates the overall accuracy and per-class performance metrics.

---

## 4. Technical Architecture
*   **Core**: ARM Cortex-M4 @ 80MHz.
*   **Framework**: STMicroelectronics X-CUBE-AI (v8.1.0).
*   **Model Input**: 48x48 RGB image (6912 bytes).
*   **Model Output**: 5-class softmax probabilities.
*   **Telemetry**: HTTP/1.1 via SPI-to-WiFi Bridge.

## 5. Usage Instructions
1.  **Preparation**: Run `python labelCreation.py` to generate the validation CSVs from your local dataset.
2.  **Live Node**: Flash the `CustomCNN` or `MCUNET` project. Monitor the UART console (115200 baud) to see the WiFi connection and DHCP status.
3.  **Benchmarking**: Run `python validate_with_dataset.py` to send images over serial and calculate the model's accuracy on real hardware.
4.  **Energy Profiling**: Flash the `PowerMeasurement` projects and use an external ammeter on the IDD jumper to capture the 20-inference energy burst.
