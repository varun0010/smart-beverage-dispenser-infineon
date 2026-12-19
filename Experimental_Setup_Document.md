# Experimental Setup Document
# Smart Beverage Dispenser Retrofit Using Infineon PSoC Edge

## 1. Purpose

This document describes the experimental setup used to develop and validate the Smart Beverage Dispenser Retrofit project. It covers the hardware, software, connections, and configuration required to reproduce the current implementation.

## 2. Hardware Setup

### 2.1 Components

| Component | Role | Notes |
|---|---|---|
| Infineon PSoC Edge E84 Evaluation Board (`KIT_PSE84_EVAL_EPC2`) | Main processing platform (CM55 + CM33 cores) | Runs voice assistant, IPC, and control logic |
| On-board PDM microphone | Voice input | Used for wake word and command capture |
| PSoC 4000 board | Liquid-level sensor interface | Separate module; integration pending |
| Liquid-level sensor (CAPSENSE-based) | Measures liquid level | Connected to PSoC 4000 module |
| Display module | User interface | Integration pending |
| USB cable (Type-C / kit-provided) | Power, programming, USB-UART | Connects kit to host PC |

### 2.2 Connections

1. **PSoC Edge E84 kit ↔ Host PC:** USB cable for programming and serial debug (KitProg3 USB-UART).
2. **PDM microphone:** On-board (no external wiring required for the default kit mic).
3. **PSoC 4000 liquid-level module:** Connected as a separate sensing subsystem (sensor-to-PSoC 4000 per the `MSCLP_CAPSENSE_liquid_level_sensing_2` reference). Final interface to the E84 is part of remaining integration work.
4. **Display / Pump / Relay:** Not wired in the current simulation build; reserved for final integration.

### 2.3 Board Configuration

- Use the default jumpers/switch settings for the `KIT_PSE84_EVAL_EPC2` (power via USB, KitProg3 enabled).
- Ensure the kit enumerates on the host as a USB device (KitProg3) before programming.

## 3. Software Setup

### 3.1 Required Tools

| Software / Tool | Version / Notes | Purpose |
|---|---|---|
| ModusToolbox | 3.6 (project) / 3.9 (used for build) | Project creation, build, program |
| GCC ARM toolchain | Bundled with ModusToolbox | Compilation (default) |
| LLVM Embedded Toolchain for Arm | Supported alternative | Compilation |
| DEEPCRAFT Audio Enhancement | Middleware (project dep) | Audio front-end / enhancement |
| DEEPCRAFT Voice Assistant | Middleware (project dep) | Wake word + command recognition |
| FreeRTOS | Middleware | Task scheduling on CM33 Non-Secure |
| MTB IPC (`mtb-ipc`) | Middleware | CM55 ↔ CM33 NS communication |
| Serial terminal (Tera Term / PuTTY / HTerm) | Any | Debug output |

### 3.2 Project Setup

1. Clone or copy the project to a local working directory.
2. Open a ModusToolbox terminal in the project root (or open the project in the Eclipse IDE for ModusToolbox).
3. Ensure dependencies are fetched (Library Manager / `make getlibs` as needed for your environment).
4. Confirm the BSP target is `APP_KIT_PSE84_EVAL_EPC2`.

### 3.3 Serial Terminal Settings

| Setting | Value |
|---|---|
| Port | KitProg3 USB-UART COM port (check Device Manager) |
| Baud rate | 115200 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Flow control | None |

## 4. Firmware Configuration

### 4.1 Wake Word & Voice Model

- Custom wake word: **"Hey Dispenser"**
- Model location: `proj_cm55/source/voice_assistant/va_models/Smart_Beverage_Dispenser/`
- The CM55 voice assistant task (`proj_cm55/source/voice_assistant/va_task.c`) loads the model and initializes DEEPCRAFT audio enhancement.

### 4.2 IPC Configuration

- Shared command structure: `voice_command_ipc.h`
- CM55: initializes IPC sender and transmits `voice_command_t` after recognition.
- CM33 Non-Secure: initializes IPC receiver and processes commands via FreeRTOS tasks.

### 4.3 Beverage Mapping

| Beverage | Identifier | Example command |
|---|---|---|
| Water | 0 | "Dispense water 150" |
| Juice | 1 | "Dispense juice 200" |
| Coffee | 2 | "Dispense coffee 100" |

## 5. Build & Program

From the project root in a ModusToolbox shell:

```bash
make -j4 all
make program
```

This builds the CM33 Secure, CM33 Non-Secure, and CM55 images and programs the kit.

## 6. Test Procedure

1. Open the serial terminal with the settings above.
2. Reset/power-cycle the board and observe initialization logs.
3. Say **"Hey Dispenser"** (wake word).
4. Say a command, e.g. **"Dispense water 150"**.
5. Verify the terminal shows: wake-word detected, command/intent/variables, IPC send, CM33 receipt, and "Dispensing completed (SIMULATION)".
6. (Optional) Press **USER BTN1** for push-to-talk and issue a command without the wake word.

## 7. Expected Output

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

## 8. Safety & Notes

- The current build uses **simulation** for dispensing (no pump/relay actuation). Do not connect mains-powered pumps without proper isolation and driver circuitry.
- Liquid-level sensing is handled by a separate PSoC 4000 module; validate sensor readings independently before coupling with dispensing control.
- Keep liquids away from the E84 evaluation board and electronics.
