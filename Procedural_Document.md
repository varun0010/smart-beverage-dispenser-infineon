# Procedural Document
# Smart Beverage Dispenser Retrofit Using Infineon PSoC Edge

## 1. Introduction

This document explains the step-by-step procedure followed during the development of the Smart Beverage Dispenser Retrofit project using the Infineon PSoC Edge E84 platform. The project focuses on implementing voice-based beverage selection, quantity recognition, inter-processor communication, and dispensing decision logic. A separate PSoC 4000-based module is planned for liquid-level monitoring.

The implementation is divided into multiple stages to simplify development, testing, and integration.

## 2. Development Procedure

### Step 1: Understanding the Hardware Platform

The Infineon PSoC Edge E84 evaluation board was selected as the main processing platform.

The board provides multiple processing cores, including:
- CM55 Core
- CM33 Secure Core
- CM33 Non-Secure Core

The CM55 core is used for voice processing, while the CM33 Non-Secure core handles command reception and dispensing decision logic.

**Reason for this approach:** Separating voice processing and application logic reduces the responsibilities of individual cores and provides a modular system architecture.

### Step 2: Setting Up the Development Environment

The development environment was prepared using:

- ModusToolbox 3.9
- GCC ARM toolchain
- LLVM ET Arm toolchain
- Required PSoC Edge BSP and middleware dependencies
- DEEPCRAFT voice processing components

The sample voice assistant application was used as the starting point for development.

The project was configured for the `APP_KIT_PSE84_EVAL_EPC2` target.

**Reason for this approach:** Starting with the available voice assistant example provided the necessary audio processing and wake-word infrastructure.

### Step 3: Implementing the Custom Wake Word

The default voice assistant model was customized for the beverage dispenser application.

The wake word selected was:

**"Hey Dispenser"**

The custom model files were maintained under:

`proj_cm55/source/voice_assistant/va_models/Smart_Beverage_Dispenser/`

The voice assistant continuously monitors microphone input for the configured wake word.

When the wake word is detected, it activates the command recognition stage.

**Reason for this approach:** A custom wake word allows users to activate the dispenser without pressing a physical button.

### Step 4: Implementing Voice Command Recognition

After detecting the wake word, the system listens for a beverage selection and requested quantity.

Example command:

**"Dispense water 150"**

The voice assistant extracts:
- Intent: `DISPENSE`
- Beverage: `Water`
- Quantity: `150`

The recognized information is converted into a structured command.

**Reason for this approach:** Extracting the beverage and quantity separately makes it easier for the application to process different dispensing requests.

### Step 5: Designing the IPC Communication Structure

The CM55 and CM33 Non-Secure cores need to exchange the recognized command information.

A shared header file named `voice_command_ipc.h` was created.

The command structure is:

```c
typedef struct
{
    uint32_t intent;
    uint32_t beverage;
    uint32_t quantity;
} voice_command_t;
```

The structure contains three fields:

1. `intent` – Identifies the requested operation.
2. `beverage` – Identifies the selected beverage.
3. `quantity` – Stores the requested quantity.

The beverage identifiers are defined as:

| Beverage | Identifier |
|---|---|
| Water | 0 |
| Juice | 1 |
| Coffee | 2 |

**Reason for this approach:** A common data structure ensures that both processor cores interpret the transferred command consistently.

### Step 6: Implementing IPC on the CM55 Core

The CM55 application was modified to send recognized voice commands through the MTB IPC middleware.

After extracting the intent, beverage, and quantity, the application creates a `voice_command_t` structure and sends it using the IPC mailbox sender.

The IPC sender is initialized during application startup.

**Reason for this approach:** The CM55 core handles voice processing, so transferring only the recognized command avoids sending unnecessary audio data to the application-processing core.

### Step 7: Implementing IPC Reception on CM33 Non-Secure

The CM33 Non-Secure application was modified to initialize the IPC mailbox receiver.

A dedicated receiver task waits for incoming messages from the CM55 core.

When a message arrives, the received command structure is passed to the application processing queue.

The command-processing task then reads the beverage and quantity information.

**Reason for this approach:** Separating message reception from application processing prevents communication handling from becoming mixed with dispensing logic.

### Step 8: Implementing FreeRTOS Task Management

FreeRTOS was integrated into the CM33 Non-Secure application to manage the different processing activities.

The main tasks are:

| Task | Responsibility |
|---|---|
| IPC Receiver Task | Receives commands from CM55 |
| Control Task | Processes beverage and quantity information |
| Sensor Monitoring Task | Reserved for liquid-level monitoring integration |

The IPC receiver and control logic are handled as separate tasks.

**Reason for this approach:** Task-based processing provides a structured way to manage communication and application logic independently.

### Step 9: Implementing Dispensing Decision Logic

After receiving the command, the CM33 Non-Secure core identifies the requested beverage and quantity.

For example:

- Beverage ID: 0
- Quantity: 150 mL

The application identifies beverage ID 0 as water and displays the requested quantity.

The current implementation uses simulation logic to demonstrate the dispensing operation.

**Reason for this approach:** Testing the decision logic through simulation allows the voice recognition and communication stages to be validated before integrating physical dispensing hardware.

### Step 10: Building and Programming the Firmware

After implementing the required changes, all three processor subprojects were built.

The build command used was:

```bash
make -j4 all
```

After successful compilation, the firmware was programmed onto the PSoC Edge E84 board using:

```bash
make program
```

The serial terminal was used to observe initialization messages, voice recognition results, IPC communication, and dispensing output.

**Reason for this approach:** Building all subprojects together ensures that the processor applications and shared communication components are compiled as part of the complete firmware.

## 3. Overall Algorithm

The overall operation of the system is as follows:

1. Initialize the PSoC Edge E84 application.
2. Initialize DEEPCRAFT audio enhancement.
3. Initialize the voice assistant and IPC sender.
4. Continuously monitor microphone input.
5. Detect the wake word "Hey Dispenser".
6. Activate voice command recognition.
7. Recognize the beverage and requested quantity.
8. Store the recognized information in the command structure.
9. Send the command from CM55 to CM33 Non-Secure using IPC.
10. Receive the command using the CM33 IPC receiver task.
11. Pass the received command to the control task.
12. Identify the beverage and quantity.
13. Execute the dispensing decision logic.
14. Display the result through the serial terminal.
15. Return to wake-word monitoring.

## 4. Testing and Validation Procedure

The following tests were performed to validate the implemented modules.

| Test Case | Procedure | Expected Result |
|---|---|---|
| Voice assistant initialization | Power on the E84 board | Initialization messages appear |
| Wake-word detection | Say "Hey Dispenser" | Wake word is detected |
| Command recognition | Say "Dispense water 150" | DISPENSE intent and quantity are extracted |
| IPC transmission | Send a recognized command | CM55 transfers command to CM33 |
| IPC reception | Observe CM33 output | Beverage and quantity are received |
| Decision logic | Process the received command | Correct beverage and quantity are displayed |
| PTT operation | Press USER BTN1 and give a command | Command recognition works without wake word |

## 5. Implementation Results

The following functions were successfully demonstrated:

- DEEPCRAFT audio enhancement initialization.
- Custom wake-word detection.
- Voice command recognition.
- Beverage identification.
- Quantity extraction.
- IPC communication between CM55 and CM33 Non-Secure.
- Command processing using FreeRTOS tasks.
- Dispensing decision logic through simulation.

Example tested command:

- **Voice input:** "Hey Dispenser, dispense water 150"
- **Recognized intent:** DISPENSE
- **Beverage:** Water
- **Quantity:** 150 mL
- **Result:** Dispensing completed (SIMULATION).

## 6. Current Limitations and Further Integration

The current implementation demonstrates the voice-processing and command-communication pipeline.

The following activities require further integration and validation:

1. Integration and testing of the PSoC 4000 liquid-level sensor.
2. Integration and validation of the display interface.
3. Physical pump and relay control for actual dispensing.
4. Complete system testing with all hardware modules.

## 7. Conclusion

The development procedure successfully established a voice-controlled application using the Infineon PSoC Edge E84 platform.

The custom wake word activates the voice assistant, and the recognized beverage and quantity are transferred from CM55 to CM33 Non-Secure using MTB IPC.

FreeRTOS is used to organize command reception and processing on the CM33 Non-Secure core. The dispensing decision logic has been tested using simulation.

This modular implementation provides the foundation for further integration of liquid-level monitoring, display functionality, and physical dispensing hardware.
