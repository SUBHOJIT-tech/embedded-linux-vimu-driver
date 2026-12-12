# Custom Embedded Linux BSP & Virtual IMU Character Device Driver

An out-of-tree Linux Kernel Character Device Driver (`v_imu.ko`) and user-space telemetry client (`imu_reader`) running on a custom **Buildroot ARM Cortex-A9 (`vexpress-a9`)** Linux 6.1.44 distribution on QEMU.

## Architecture & Kernel Mechanisms
- **Custom Linux BSP (Buildroot):** Compiled cross-toolchain, Linux Kernel (`zImage`), Device Tree (`vexpress-v2p-ca9.dtb`), and BusyBox RootFS from source.
- **Character Device Driver (`v_imu.c`):**
  - Dynamic major/minor allocation (`alloc_chrdev_region`) and `/dev/v_imu0` device node creation via `class_create` / `device_create`.
  - **High-Resolution Timer (`hrtimer`):** Periodic interrupt-context telemetry generation (Accel X/Y/Z in mg + Temperature).
  - **Blocking I/O & Synchronization:** `wait_event_interruptible` / `wake_up_interruptible` wait-queues, `mutex` locking, and safe `copy_to_user` / `copy_from_user` transfers.
  - **Custom `unlocked_ioctl` Interface:** Supports runtime sampling period reconfiguration (`VIMU_IOC_RATE`) and sequence resets (`VIMU_IOC_RESET`).

## Sample Target Execution (`QEMU vexpress-a9`)
```sh
# insmod /root/v_imu.ko
v_imu: Registered /dev/v_imu0 (Major:248 Minor:0)
# /root/imu_reader 150
v_imu: Sampling period updated to 150 ms
[USER-SPACE] Configured driver rate to 150 ms via IOCTL
PKT #15 | Accel(mg): X=-45, Y=-35, Z=1005 | Temp: 32.65 C
PKT #16 | Accel(mg): X=-28, Y=-4, Z=1012 | Temp: 32.66 C
# rmmod v_imu
v_imu: Module unloaded cleanly