# Debugging a sensor that crashes when it times out

Three channels time out. The firmware skips each reading, then tries to average the batch. The debugger stops in an infinite loop shared by four fault handlers. **Which reading made it crash?**

Start with case 2. Find the instruction, explain its operands, then change one reading and predict the result. Next compare cases 1 and 8 to see how the same bug reaches HardFault.

This walkthrough uses the **STM32G474 Cortex-M4F**. Other Cortex-M cores can have different fault registers and frame formats.

Use a NUCLEO-G474RE with normal flash boot. The samples are simulated in RAM so every take is repeatable. The CPU faults are real. Use a board whose flash you can overwrite. Reserve shared hardware first. Set `trigger` at `fault_ready` to choose a case. The firmware clears the selection before each run.

The LED blinks while the firmware waits for a case and freezes when one crashes. To recover, let the CPU run and hold the blue user button (B1, PC13) briefly. `Default_Handler` then resets the chip and the main loop starts again. The reset clears the fault registers and restores the RAM variables, so record your evidence first. The handler is ordinary C and requires a valid handler stack. To inspect the original SP, LR and other registers, stop at its very first instruction with `thbreak *Default_Handler`, before the compiler-generated prologue runs.

## Build and connect

### Build in PowerShell

Install Arm GNU tools, CMake 3.22+, Ninja (available with STM32CubeCLT) and OpenOCD with the STM32G4 scripts. Put their bin directories on PATH. Open two terminals at the project root. In terminal A run

```powershell
cmake -S . -B build-windows/g474 -G Ninja "-DCMAKE_TOOLCHAIN_FILE=arm-none-eabi.cmake"
cmake --build build-windows/g474
arm-none-eabi-size build-windows/g474/faultfw-g474.elf
```

This builds for the G474. The fault code uses only Arm system registers, so it also suits other Cortex-M3, M4, M7 and M33 chips. Cortex-M0, M0+ and M23 lack the fault registers used here. To build for the STM32G5 (Cortex-M33, TrustZone disabled), use a separate folder.

```powershell
cmake -S . -B build-windows/g5 -G Ninja "-DCMAKE_TOOLCHAIN_FILE=arm-none-eabi.cmake" -DFAULT_TARGET=g5
cmake --build build-windows/g5
```

To add a chip, copy a file in `targets/` and set its CPU flags. Use `targets/board_none.c` if you don't need the LED or button. Set `FAULT_LINKER` if its memory doesn't match `fault.ld`. The recorded addresses and results below come from the G474, and the OpenOCD commands are for that chip. Expect different values on other chips.

The CMake flags `-fno-inline` and `-fno-optimize-sibling-calls` keep the calls visible. Keep the ELF and source from the same build. To rehearse without a probe, use the [GDB launch command](#start-gdb-on-your-pc) and run just these commands offline.

```gdb
disassemble /r sensor_read_average
disassemble /r check_firmware_version
disassemble /r restore_callback
```

Look for `udiv`, `udf` and `blx`. These examples deliberately violate C rules, including division by zero. Another compiler or optimization level can generate different instructions. Check what your build actually runs.

### Choose one connection

**A. Local USB or VirtualHere.** OpenOCD runs on the computer that sees the ST-LINK. For VirtualHere, start the client, claim the exact ST-LINK through your rack's reservation procedure and wait for the Windows debug interface to become ready. Treat the forwarded device like local USB. For a directly connected board skip forwarding.

In terminal A replace SERIAL with the full ST-LINK serial. Leave this process running.

```powershell
openocd -f interface/stlink.cfg -c "adapter serial SERIAL" -c "transport select hla_swd" -f target/stm32g4x.cfg
```

The first file selects ST-LINK. The serial selects one probe. The transport selects SWD for this OpenOCD 0.12 HLA configuration. The last file provides the STM32G4 target and flash driver. Wait for the GDB listener on port 3333. If OpenOCD cannot find the files, add `-s "C:/path/to/openocd/scripts"` before the first `-f`. If the probe is busy, check the serial and the existing owner. Do not disconnect someone else's session.

**B. OpenOCD over SSH.** Keep the USB device on the Linux host. Release any VirtualHere claim first. The Linux account needs probe access and OpenOCD with the same scripts. Reserve shared hardware before opening the probe. In terminal A substitute your SSH destination for user@host and your serial for SERIAL.

```powershell
ssh -o ExitOnForwardFailure=yes -L 127.0.0.1:3333:127.0.0.1:43127 user@host
```

In the resulting Linux shell start the server for that board.

```sh
openocd -f interface/stlink.cfg -c "adapter serial SERIAL" -c "transport select hla_swd" -f target/stm32g4x.cfg -c "bindto 127.0.0.1" -c "tcl_port disabled" -c "telnet_port disabled" -c "gdb_port 43127"
```

```text
Windows GDB -> localhost:3333 -> SSH -> Linux localhost:43127 -> OpenOCD -> SWD -> G474
```

Read the forwarding rule from left to right. The first loopback address and port belong to your PC. The second pair are reached from the remote host. SSH carries GDB traffic. The ELF and source stay on Windows, and GDB sends the bytes to program with `load`. The remote OpenOCD service stays on loopback. There is no need to expose a debug port to the network. If 3333 is busy locally, change just the left port and use that same port in GDB. If the tunnel connects but GDB fails, check that the remote terminal actually reports a GDB listener on 43127.

Keep terminal A open. When finished, disconnect GDB first, stop OpenOCD with Ctrl+C, then type `exit` in the SSH shell and release the reservation. For the Studio USB demo use path A after closing path B.

### Start GDB on your PC

Both paths use the same terminal B command.

```powershell
arm-none-eabi-gdb -nx -q build-windows/g474/faultfw-g474.elf
```

All following blocks labeled GDB go at the GDB prompt. Enter one line at a time and wait for each stop.

```gdb
set pagination off
set remotetimeout 10
target extended-remote localhost:3333
monitor reset halt
load
monitor reset halt
compare-sections .isr_vector
compare-sections .text
maintenance flush register-cache
thbreak *fault_ready
info breakpoints
continue
```

The first reset halts the core for programming. **`load` writes flash**. The second reset halts the new image at its reset vector. Check that both the vector table and program text match the ELF before continuing. Discard cached register values after resetting. `thbreak` sets a temporary hardware breakpoint that disappears when hit. The star selects the exact instruction address, before a function prologue can change SP or LR.


## Find the failing C line

The program counter (PC) tells you what the CPU is executing now. To see where it came from, look for the registers the CPU saved on the stack when it took the exception. That block of memory is the **exception frame**.

### Identify the exception

At `fault_ready` select the sensor demo. The firmware reads `trigger`, clears it, enables the traps in `configure_faults` and runs the case. Stop at the handler's first instruction.

```gdb
set variable trigger = 2
thbreak *Default_Handler
continue
frame 0
info registers pc lr msp psp
x/i $pc
p/d (*(unsigned int *)0xe000ed04 & 511)
p/x (*(unsigned int *)0xe000ed14 & 0x10)
set $cfsr = *(unsigned int *)0xe000ed28
p/x $cfsr
p/x ($cfsr & 0x3838)
```

| Question | Evidence in case 2 |
|---|---|
| Which handler is running? | The live PC points into `Default_Handler`. The low nine bits of ICSR give **6**, UsageFault. |
| Why did the divide trap? | The CCR check gives `0x10`. Bit 4 enables the integer divide-by-zero trap. CFSR gives `0x02000000`, bit 25 (DIVBYZERO). |
| Can I read a frame? | `CFSR & 0x3838` is zero here. If any of these frame save, restore or floating-point preservation flags are set, investigate that failure first; do not assume the frame is reliable. |

### Find the exception frame

At handler entry the link register (LR) contains a special value called `EXC_RETURN`. **Bit 2 selects the interrupted stack.** A clear bit selects the main stack pointer (MSP). A set bit selects the process stack pointer (PSP). Handler code itself uses MSP.

```gdb
set $exc = (unsigned int)$lr
set $base = ($exc & 4) ? (unsigned int)$psp : (unsigned int)$msp
p/x $base
p/x (unsigned int)&_ebss
p/x (unsigned int)&_estack
```

Here LR was `0xfffffff9` and MSP was `0x20002fb8`. Bit 4 is set, so the basic frame needs 32 bytes. An extended frame needs 104. Allow another four bytes for possible alignment padding. Check word alignment and that the frame fits between `_ebss` and `_estack` for this image's main stack. The RAM below `_ebss` already holds variables and the worker stack.

```gdb
set $framep = (unsigned int *)$base
x/8wx $framep
p/x $framep[5]
set $site = $framep[6]
p/x $site
p/x $framep[7]
p/d ($framep[7] & 0x1ff)
p/x ($framep[7] & 0x01000000)
```

Read the dump from low to high. Each word is four bytes. GDB starts the array index at zero.

```text
Index      [0]   [1]   [2]   [3]   [4]   [5]   [6]   [7]
Saved       R0    R1    R2    R3   R12    LR    PC   xPSR
Offset      00    04    08    0c    10    14    18    1c   (hex)
```

For this case expect exception number **0** in the saved status register (xPSR), meaning Thread mode. Check that bit 24 is set (Thumb state) and the saved PC is inside the image's code. An even instruction address is normal.

### Decode the instruction at the saved PC

```gdb
x/i $site
info line *$site
list *$site
disassemble sensor_read_average
info registers r5 r6
bt
```

On our G474 the saved PC was **0x08000074**. GDB decoded `udiv r0, r6, r5` and resolved it to [main.c](main.c), `return total / valid;`. Read the instruction as `r0 = r6 / r5`. R5 is the divisor. R5 and R6 are outside the eight saved words, but we stopped before any handler instruction could change them. Use the operands from your own disassembly if the build differs.

If a tool highlights the closing brace, run `disassemble /s sensor_read_average`. Multiple source lines can map to the same instruction address.

Select the frame named `sensor_read_average` in `bt`. Substitute its number for 2 below. If GDB cannot unwind or a variable is optimized out, use the disassembly and entry registers above. The samples are global.

```gdb
frame 2
info locals
p/x samples
list sensor_read_average
frame 0
```

GDB showed **total = 0, valid = 0**. All three readings were `0xffff`, the timeout sentinel. Each `continue` skipped `++valid`. No individual reading caused the crash. The averaging code assumed at least one reading would succeed.

### Prove it by changing one input

```gdb
monitor reset halt
maintenance flush register-cache
thbreak *fault_ready
continue
set variable samples[1] = 240
set variable trigger = 2
thbreak *fault_ready
continue
p/d result
```

The next poll should show 240. Two channels still timed out. One valid channel made the denominator one. The production fix is to return a no-data status before dividing when valid is zero. Reporting a measured zero would conceal the loss of all sensors.

## How the same instruction becomes a HardFault

Run this block twice. Use trigger **1** first, then repeat from reset with **8**. Save the results before each reset.

```gdb
monitor reset halt
maintenance flush register-cache
thbreak *fault_ready
continue
set variable trigger = 1
thbreak *Default_Handler
continue
p/d (*(unsigned int *)0xe000ed04 & 0x1ff)
p/x (*(unsigned int *)0xe000ed24 & 0x40000)
p/x (*(unsigned int *)0xe000ed2c & 0x40000000)
x/wx 0xe000ed28
disassemble /r check_firmware_version
```

| Trigger | Active exception | SHCSR.USGFAULTENA | HFSR.FORCED | CFSR |
|---|---|---|---|---|
| 1 | 6, UsageFault | `0x40000` | 0 | `0x00010000`, UNDEFINSTR |
| 8 | 3, HardFault | 0 | `0x40000000` | `0x00010000`, UNDEFINSTR |

Both runs call `check_firmware_version(255)`. In this build `__builtin_trap()` emits `udf #255`. Case 8 disables the configurable fault handlers, so the processor escalates the UsageFault to HardFault. **The handler changed. The cause stayed the same.** On a different crash, priority can also prevent a configurable handler from running.

To verify the instruction yourself, repeat the [frame checks](#find-the-exception-frame) at each stop using the current LR and stack pointers. Run `x/i $site`. Both saved PCs should land on the same `udf`. Recalculate `$site` each time because GDB keeps convenience variables across target resets.


## More cases to investigate

Use the reset and trigger sequence above for each run. Read the active exception and CFSR afresh. These are observations from the tutorial board. Timing and the memory map matter, especially for stores.

| Trigger | Application story | What the G474 showed |
|---|---|---|
| 1 | check_firmware_version traps on an unsupported settings version | UsageFault, UNDEFINSTR |
| 2 | sensor_read_average discards every reading | UsageFault, DIVBYZERO |
| 3 | decode_timestamp reads a word after a one-byte packet header | UsageFault, UNALIGNED. Check length and decode the bytes in packet order |
| 4 | read_latest_sample receives an invalid capture buffer address | Precise BusFault, BFAR 0x20100000. Compare with `p/x capture_address` |
| 5 | log_temperature writes through a bad log cursor | IMPRECISERR, CFSR 0x400. The store can complete asynchronously, so the saved PC can point past it. Replay at log_temperature and inspect write_cursor |
| 6 | restore_callback masks the low bits of a saved function pointer | INVSTATE. Clearing the Thumb tag makes the call invalid |
| 7 | run_update jumps through a bad firmware entry address | MemManage, IACCVIOL in the execute-never system region |
| 8 | The same version check runs with configurable faults disabled | HardFault. HFSR.FORCED at 0xe000ed2c, underlying UNDEFINSTR in CFSR |
| 9 | sample_task consumes a bad buffer on a worker stack | Precise BusFault. For the PSP take set up the worker stack as below |
| 10 | measure_battery applies a bad calibration pointer after floating-point math | BusFault, extended FP frame, EXC_RETURN 0xffffffe9 |


On our STM32G5 (Cortex-M33), cases 2, 4, 5, 8 and 10 were checked. These results differed from the table.

| Trigger | What the G5 showed |
|---|---|
| 5 | **Precise** BusFault, CFSR 0x8200, BFAR 0x20100000. The saved PC is the store itself, so the imprecise fault comparison below needs the G474 |
| 10 | EXC_RETURN 0xffffffa8 |


For the basic frames, EXC_RETURN was 0xffffffb8. Bits 2 and 4 have the same meaning.

### Compare a bad read and a bad write

Cases 4 and 5 use the same bad address. Predict which stop lets you name the instruction. At each handler entry run

```gdb
set $cfsr = *(unsigned int *)0xe000ed28
p/x ($cfsr & 0xff00)
p/x capture_address
disassemble read_latest_sample
disassemble log_temperature
```

* **Case 4, precise load.** With `PRECISERR` and `BFARVALID` set (`0x8200`), read BFAR with `x/wx 0xe000ed38`. It identifies the data address, `0x20100000`. Repeat the frame checks from case 2 using this stop's LR and SP. The saved PC identifies the `ldr` instruction in flash. Which register supplied its address?
* **Case 5, delayed store.** With only `IMPRECISERR` (`0x0400`), ignore BFAR. The saved PC tells you where execution was interrupted. To test the store, replay case 5 with `thbreak *log_temperature` in place of the handler breakpoint. Before the store, compare `p/x write_cursor` and `info registers r0 r1` with the `str` operands. Here R0 holds the bad address and R1 holds 23.

### Find the worker's frame

For case 9 only, at the entry breakpoint on `fault_ready`, enter `set $psp = (unsigned int)&g_psp_stack[128]` and `set $control = 2` before setting the trigger and continuing. This is a debugger exercise specific to this build. The G474 reported EXC_RETURN `0xfffffffd`. Use PSP and check the frame against `&g_psp_stack[0]` through `&g_psp_stack[128]` (exclusive). Reset before the next take.

## Repeat the diagnosis in BKPT Analyzed Studio

In GDB run `monitor reset halt`, `disconnect`, then `quit`. Stop OpenOCD with Ctrl+C. Open the project folder in Studio and select the G474 probe and the same ELF. Start the session and stop at fault_ready. Enable UsageFault catch in **Fault Analyzer**. In **Call Stack**, add trigger as an expression, set it to 2 and continue. Follow the recovered PC to the division. Select sensor_read_average and show the zero count next to the three timeouts.

Disconnect and release the probe when finished.

For the hardware rules behind these checks, see ST's [exception entry and return](https://www.st.com/resource/en/programming_manual/DM00046982-.pdf#page=43) and [fault status registers](https://www.st.com/resource/en/programming_manual/DM00046982-.pdf#page=237).
