# Arm64 HobbyOS For Raspeberry PI

HobbyOS is a small AArch64 bare-metal kernel targeting Raspberry Pi 3, Pi 4(comming soon),
and Pi 5. It currently provides higher-half virtual memory, PL011 UART output,
exception vectors, and timer interrupts.


## Prerequisites
The build expects an AArch64 cross-toolchain:

```text
aarch64-unknown-linux-gnu-gcc
aarch64-unknown-linux-gnu-ld
aarch64-unknown-linux-gnu-objcopy
```

QEMU is also required to run the Raspberry Pi 3 simulation.

## Connecting with Raspeberry PI
![Alt text](pi5_gpio.png)
![Alt text](pi5_uart.png)

## Raspberry Pi 5 boot notes

The current Pi 5 UART address is RP1 UART0 at `0x1f00030000`, routed through
GPIO 14 and GPIO 15. A minimal `config.txt` for bare-metal bring-up is:

```ini
arm_64bit=1
kernel=kernel8.img
enable_rp1_uart=1
pciex4_reset=0
uart_2ndstage=1
```

If you boot the kernel successfully on the Pi 5, you will see the following logs
![Alt text](pi5_logs.png)

## Building

Available board configurations:

```sh
# Raspberry Pi 3 under QEMU
make -B BOARD=pi3 PI3_TARGET=qemu

# Physical Raspberry Pi 3
make -B BOARD=pi3 PI3_TARGET=real

# Raspberry Pi 5
make -B BOARD=pi5

# Clear up
make clean
```

The resulting boot image is `kernel8.img`.

## Running Raspberry Pi 3 in QEMU

```sh
qemu-system-aarch64 \
    -M raspi3b \
    -kernel kernel8.img \
    -serial stdio \
    -display none
```

The QEMU configuration uses the ARM generic physical timer. Its core-local
interrupt routing registers are at `0x40000040` and `0x40000060`, so the
`0x40000000` peripheral window must be mapped.

The physical Pi 3 configuration currently uses the BCM ARM timer around
`0x3f00b400`. That path only accesses the main `0x3f000000` peripheral window
and therefore does not require the additional core-local mapping.

## MMU layout

The kernel is linked at virtual address `0xffff000000080000`. Translation table
entries map physical memory into the higher half using:

```text
virtual address = 0xffff000000000000 + physical address
```

The Pi 3 and Pi 4 translation setup is implemented in `arch/mmu.S`.

Pi 5 uses `arch/mmu_pi5.S` because its peripheral addresses are above the
32-bit physical-address range:

| Region | Physical range | PUD index |
| --- | --- | ---: |
| RAM | `0x0000000000` onward | `0x00` |
| BCM2712/GIC | `0x107fe00000`–`0x1080000000` | `0x41` |
| RP1 peripherals | `0x1f00000000`–`0x1f00200000` | `0x7c` |

Each PUD entry selects a separate level-2 table covering a 1 GiB window. The
level-2 block descriptors map 2 MiB each. Pi 5 configures `TCR_EL1.IPS` for
40-bit physical addresses.

## Source layout

```text
arch/                 AArch64 boot, exception, library, and MMU assembly
include/board/        Board-specific physical addresses and configuration
src/                  Kernel, UART, interrupt, timer, and printing code
link.lds              Higher-half kernel linker script
Makefile              Board selection and cross-compilation
```
