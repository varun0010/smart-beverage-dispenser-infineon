# Smart Beverage Dispenser Retrofit Using Infineon PSoC Edge

A voice-controlled smart beverage dispenser retrofit built on the **Infineon PSoC Edge E84** platform. The system uses a custom wake word ("**Hey Dispenser**") to activate voice command recognition, then dispenses a requested beverage quantity based on the recognized command.

> **Status:** Core voice + IPC + dispensing-decision pipeline implemented and tested on PSoC Edge E84. Liquid-level sensor, display, and physical pump/relay integration are pending.

## Project Overview

The project upgrades a conventional beverage dispenser with hands-free voice control and intelligent liquid-level monitoring.

- **Wake word:** "Hey Dispenser"
- **Example command:** "Dispense water 150"
- **Voice processing:** CM55 core (DEEPCRAFT audio enhancement + voice assistant)
- **Application logic:** CM33 Non-Secure core (FreeRTOS tasks for IPC receive + command processing)
- **Inter-processor communication:** MTB IPC mailbox with a shared command structure
- **Liquid-level sensing (planned/integration):** Separate PSoC 4000-based sensor module

## Demo (Serial Output)

```text
DEEPCRAFT Audio Enhancement initialized
IPC sender initialized
Voice Assistant initialized!

Wake-word detected!
Command detected: dispense water 150

Intent name: DISPENSE
Variable values: water 150

Sending command to CM33...

Beverage: 0, Quantity: 150

===============================
DISPENSER
Beverage: Water
Requested quantity: 150 mL
Dispensing completed (SIMULATION).
===============================
```

## System Architecture

| Block | Description |
|---|---|
| Voice Input | PDM microphone captures user speech |
| Wake-Word Detection | Detects the custom wake word "Hey Dispenser" |
| Voice Recognition | Extracts intent, beverage type, and quantity |
| CM55 Processing | Runs voice assistant and prepares command |
| IPC Communication | Sends `voice_command_t` from CM55 to CM33 Non-Secure |
| CM33 Decision Logic | Identifies beverage/quantity and runs dispensing logic |
| Liquid-Level Monitoring | PSoC 4000 sensor module (integration pending) |
| Display Interface | User status display (integration pending) |

## Processor Responsibilities

### CM55
- Initializes the voice assistant
- Processes microphone input
- Detects the custom wake word
- Recognizes beverage and quantity
- Sends the recognized command to CM33 Non-Secure via IPC

### CM33 Non-Secure
- Initializes IPC receiver
- Receives voice command information
- Runs FreeRTOS tasks for reception and processing
- Identifies requested beverage and quantity
- Executes dispensing decision logic (simulation)

### CM33 Secure
- Provides the secure execution environment and platform initialization

## IPC Command Structure

Shared header: [`voice_command_ipc.h`](voice_command_ipc.h)

```c
typedef struct
{
    uint32_t intent;
    uint32_t beverage;
    uint32_t quantity;
} voice_command_t;
```

| Beverage | Identifier |
|---|---|
| Water | 0 |
| Juice | 1 |
| Coffee | 2 |

## Repository Structure

```text
.
├── proj_cm55/                 # Voice assistant (wake word + command recognition, IPC sender)
│   └── source/voice_assistant/
├── proj_cm33_ns/              # FreeRTOS app (IPC receiver + dispensing decision logic)
├── proj_cm33_s/               # Secure project
├── bsps/                      # Board support (TARGET_APP_KIT_PSE84_EVAL_EPC2)
├── voice_command_ipc.h        # Shared IPC command structure
├── Makefile                   # Top-level build
├── Procedural_Document.md     # Step-by-step development procedure
├── Experimental_Setup_Document.md
└── Execution_Guide.md
```

## Build & Run (Quick)

**Prerequisites:** ModusToolbox 3.9, GCC ARM / LLVM ET Arm toolchain, PSoC Edge BSP/deps, DEEPCRAFT, FreeRTOS, MTB IPC.

```bash
# from the project root (ModusToolbox / modus-shell)
make -j4 all
make program
```

Then open a serial terminal to the board, say **"Hey Dispenser"**, followed by a command like **"Dispense water 150"**. See [Execution_Guide.md](Execution_Guide.md) for details.

## Implementation Status

| Feature | Status |
|---|---|
| Voice assistant initialization | Done |
| DEEPCRAFT audio enhancement | Done |
| Custom wake-word ("Hey Dispenser") | Done |
| Voice command recognition | Done |
| Beverage + quantity extraction | Done |
| CM55 → CM33 IPC transfer | Done |
| CM33 command processing (FreeRTOS) | Done |
| Dispensing decision (simulation) | Done |
| PSoC 4000 liquid-level sensor integration | Pending |
| Display interface | Pending |
| Physical pump/relay dispensing | Pending |

## Documentation

- [Procedural_Document.md](Procedural_Document.md) — development procedure and algorithm
- [Experimental_Setup_Document.md](Experimental_Setup_Document.md) — hardware/software setup
- [Execution_Guide.md](Execution_Guide.md) — build, program, and test steps

## Future Improvements

- Integrate physical pump control for actual dispensing
- Real-time liquid-level monitoring and low-liquid warnings
- Display beverage selection, quantity, and system status
- Improve recognition robustness across speakers/noise
- Complete end-to-end hardware validation

## Acknowledgements

Built with Infineon ModusToolbox, PSoC Edge E84, DEEPCRAFT Audio Enhancement, and FreeRTOS.
