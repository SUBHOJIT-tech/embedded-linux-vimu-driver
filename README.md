# ⚡ Cortex-M3 Preemptive Micro-RTOS Kernel

![Architecture](https://img.shields.io/badge/Architecture-ARM%20Cortex--M3-0091BD?style=for-the-badge&logo=arm&logoColor=white)
![Language](https://img.shields.io/badge/Language-C11%20%7C%20ARM%20Thumb%20Assembly-A8B9CC?style=for-the-badge&logo=c&logoColor=black)
![Target](https://img.shields.io/badge/Target-QEMU%20LM3S6965EVB-FF6F00?style=for-the-badge)
![HAL](https://img.shields.io/badge/Dependencies-Zero%20HAL%20%2F%20Bare--Metal-2EA44F?style=for-the-badge)

> **A deterministic, preemptive real-time operating system kernel built from scratch in Embedded C and ARM Thumb Assembly—zero vendor HALs, zero CMSIS, zero third-party libraries.**

---

## 🧠 System Architecture

```text
+-----------------------------------------------------------------------+
|                        USER THREAD MODE (PSP)                         |
|  +-------------------+   +-------------------+   +-----------------+  |
|  |  Task 0: Shell    |   |  Task 1: Sensor   |   | Task 2: Watchdog|  |
|  |  (UART CLI / I/O) |   |  (ADC + IIR DSP)  |   | (Stack Canary)  |  |
|  |  Stack: 1 KB PSP  |   |  Stack: 1 KB PSP  |   | Stack: 1 KB PSP |  |
|  +---------+---------+   +---------+---------+   +--------+--------+  |
|            |                       |                      |           |
+------------|-----------------------|----------------------|-----------+
             +-----------------------+----------------------+
                                     |
                      EXC_RETURN (0xFFFFFFFD)
                                     v
+-----------------------------------------------------------------------+
|                      KERNEL HANDLER MODE (MSP)                        |
|  +------------------------+   +------------------------------------+  |
|  | SysTick ISR (1 ms)     |-->| PendSV ISR (Lowest Priority 0xFF)  |  |
|  | Round-Robin Time-Slice |   | Saves/Restores R4-R11 Context      |  |
|  +------------------------+   +------------------------------------+  |
|  +-----------------------------------------------------------------+  |
|  | UART0 NVIC IRQ #5 ---> Lock-Free Power-of-2 Ring Buffer (64 B)  |  |
|  +-----------------------------------------------------------------+  |
+-----------------------------------------------------------------------+
