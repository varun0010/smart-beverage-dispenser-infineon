# Execution Guide
# Smart Beverage Dispenser Retrofit Using Infineon PSoC Edge

This guide walks through building, programming, and running the project on the PSoC Edge E84 evaluation kit.

## 1. Prerequisites

- **Hardware:** Infineon PSoC Edge E84 Evaluation Kit (`KIT_PSE84_EVAL_EPC2`), USB cable.
- **Software:** ModusToolbox (3.6+; tested with 3.9) with GCC ARM / LLVM ET Arm toolchain.
- **Middleware (fetched via project):** DEEPCRAFT Audio Enhancement, DEEPCRAFT Voice Assistant, FreeRTOS, MTB IPC, abstraction-rtos.
- A serial terminal (Tera Term, PuTTY, HTerm, or ModusToolbox terminal).

## 2. Get the Code

```bash
git clone https://github.com/varun0010/smart-beverage-dispenser-infineon.git
cd smart-beverage-dispenser-infineon
```

Or open the existing local project folder in a ModusToolbox shell.

## 3. Build

Open a **ModusToolbox shell** in the project root and run:

```bash
make -j4 all
```

This builds all three subprojects:
- `proj_cm33_s` (secure)
- `proj_cm33_ns` (non-secure, FreeRTOS + IPC receiver + control)
- `proj_cm55` (voice assistant + IPC sender)

A successful build produces ELF/HEX images under each project's `build/` directory.

## 4. Program the Board

1. Connect the PSoC Edge E84 kit to the PC via USB.
2. From the project root:

```bash
make program
```

This programs the built images to the kit using KitProg3.

> Tip: If programming fails, confirm the board enumerates (Device Manager shows KitProg3) and no other tool has the debug port open.

## 5. Open the Serial Terminal

Configure the serial terminal to the KitProg3 USB-UART COM port:

| Setting | Value |
|---|---|
| Baud rate | 115200 |
| Data | 8N1 |
| Flow control | None |

Reset the board after opening the terminal to see boot logs.

## 6. Run / Test

1. Wait for initialization:
   - `DEEPCRAFT Audio Enhancement initialized`
   - `IPC sender initialized`
   - `Voice Assistant initialized!`
2. Say the wake word: **"Hey Dispenser"**.
3. Give a command: **"Dispense water 150"** (also supports `juice`, `coffee` and other quantities).
4. Observe the CM33 output confirming beverage, quantity, and simulated dispensing.

### Push-to-Talk (optional)

Press **USER BTN1** and speak the command without the wake word.

## 7. Expected Result

```text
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

## 8. Troubleshooting

| Issue | What to check |
|---|---|
| Build fails with missing deps | Run `make getlibs` or use ModusToolbox Library Manager to fetch dependencies |
| `make program` cannot find device | Check USB cable/port, KitProg3 drivers, and that no debugger is attached |
| No serial output | Confirm correct COM port and 115200 8N1; press reset after opening terminal |
| Wake word not detected | Check microphone is enabled, speak clearly near the kit mic, verify model loaded (init logs) |
| Command not recognized | Use the supported phrasing ("Dispense &lt;beverage&gt; &lt;quantity&gt;"); try PTT with USER BTN1 |
| No IPC message on CM33 | Confirm both CM55 and CM33 images were programmed; check IPC init logs on both sides |

## 9. Repository Layout (reference)

- `proj_cm55/` — voice assistant (CM55)
- `proj_cm33_ns/` — control/dispensing logic (CM33 Non-Secure, FreeRTOS)
- `proj_cm33_s/` — secure project (CM33 Secure)
- `voice_command_ipc.h` — shared IPC command struct
- `Makefile` — top-level build

For more detail see [README.md](README.md), [Procedural_Document.md](Procedural_Document.md), and [Experimental_Setup_Document.md](Experimental_Setup_Document.md).
