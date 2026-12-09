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

## Monitoring
```sh
picocom -b 115200 $(ls /dev/tty.usb* | head -n 1)
```

The resulting boot image is `kernel8.img`.

### User-program library

`lib/build.sh` creates `lib/lib.a` from `lib/print.c` and `lib/syscall.S`. The
user-program build in `init/build.sh` links this archive into `init/init`, then
converts the executable to `init/init.bin`. The library provides user-side
`printf()` and `writeu()`; the kernel handles the resulting system call. The
kernel build does not link `lib.a`.

To make the kernel load and run the user program, follow this order:

1. Build `lib/lib.a` with `lib/build.sh`.
2. Build `init/init.bin` with `init/build.sh`, which links in `lib.a`.
3. Manually copy `init/init.bin` into the **root directory of the FAT16
   partition** inside `../Image/disk.img`, using the name `INIT.BIN`. A copy
   that remains only in the host's `init/` directory is not inside the disk
   image.
4. Rebuild the board image (for example, `make BOARD=pi5`) so the updated
   `disk.img` is included in `kernel8.img`.

The kernel loader supports `INIT.BIN` files up to 2 MiB and does not support
subdirectories or long filenames.

## Disk image and FAT16 layout

The disk image used by the build (`DISK_IMAGE`, default `../Image/disk.img`)
contains a FAT16 partition with the following layout:

| Property | Value |
| --- | ---: |
| Partition start LBA | `63` |
| Bytes per sector | `512` |
| Sectors per cluster | `4` |
| Cluster size | `2,048` bytes (2 KiB) |
| Total partition sectors | `101,745` |
| Data clusters | `25,378` |

The cluster count is calculated from the FAT boot sector after accounting for
the reserved sector, both FAT tables, and the root directory. These values were
read from the disk image; update them if the image is repartitioned or
reformatted.

### Use the downloaded FAT16 image with Bochs

Bochs can attach the raw FAT16 `.img` as an emulated IDE hard disk. From the
repository root, set the disk entry in `bochsrc` to the downloaded image. This
uses Bochs' documented [ATA hard disk configuration](https://bochs.sourceforge.io/doc/docbook/user/bochsrc.html):

```ini
ata0-master: type=disk, path="../Image/disk.img", mode=flat, cylinders=101, heads=16, spt=63, translation=none
boot: disk
```

The geometry is `101 × 16 × 63` sectors, matching the image size and the FAT16
partition that starts at LBA 63. Then start Bochs with:

```sh
bochs -q -f ./bochsrc
```

Bochs presents the image to its emulated x86 machine as an ATA disk. The BIOS
starts at the image's MBR, which locates the FAT16 partition and transfers
control to its boot sector. This lets you observe or boot the x86 boot code
contained in the image. Bochs is an x86 emulator; it does **not** run the
Raspberry Pi AArch64 `kernel8.img`. The Pi kernel uses the FAT16 image as data
through its own filesystem loader.

The kernel's loader expects the user program in the FAT16 root as `INIT.BIN`;
it supports files up to `PAGE_SIZE` (2 MiB), but not subdirectories or long
filenames.

FAT16 reserves cluster IDs `0` and `1`, so they do not identify file data.
The first usable data cluster is ID `2`; with 25,378 data clusters, this volume's
usable IDs range from `2` through `25,379` inclusive.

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

Shared translation-register setup, table storage, and mapping helpers are in
`arch/mmu/mmu.S`. Board-specific mappings are kept separately in
`arch/mmu/mmu_pi3.S`, `arch/mmu/mmu_pi4.S`, and `arch/mmu/mmu_pi5.S`.

Pi 5 requires its separate mapping implementation because its peripheral
addresses are above the 32-bit physical-address range:

| Region | Physical range | PUD index |
| --- | --- | ---: |
| RAM | `0x0000000000` onward | `0x00` |
| BCM2712/GIC | `0x107fe00000`–`0x1080000000` | `0x41` |
| RP1 peripherals | `0x1f00000000`–`0x1f00200000` | `0x7c` |

Each PUD entry selects a separate level-2 table covering a 1 GiB window. The
level-2 block descriptors map 2 MiB each. Pi 5 configures `TCR_EL1.IPS` for
40-bit physical addresses.

## Process stack and trap frame

Each process currently gets one 2 MiB stack allocation. Function calls use this
same stack by moving the stack pointer; they do not get a separate stack for
each function. `process->tf` is intended to point near the top of that
allocation, where the saved CPU register context (the trap frame) can live. It
is a context record, not another stack. The exception assembly currently saves
registers on the active stack and is not yet connected to `process->tf`, so
this process trap-frame setup is not active yet.

## Source layout

```text
arch/                 AArch64 boot, exception, and library assembly
arch/mmu/             Shared and board-specific MMU assembly
include/board/        Board-specific physical addresses and configuration
src/                  Kernel, UART, interrupt, timer, and printing code
link.lds              Higher-half kernel linker script
Makefile              Board selection and cross-compilation
```
