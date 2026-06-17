# OBSOLETE ALREAY JUST RECORD THE CLI
rm boot.o main.o liba.o uart.o kernel kernel8.img
# CROSS_COMPILE=aarch64-unknown-linux-gnu-
aarch64-unknown-linux-gnu-gcc -c boot.s -o boot.o
aarch64-unknown-linux-gnu-gcc -c lib.s -o liba.o
aarch64-unknown-linux-gnu-gcc -std=c99 -ffreestanding -mgeneral-regs-only -c main.c 
aarch64-unknown-linux-gnu-gcc -std=c99 -ffreestanding -mgeneral-regs-only -c uart.c
aarch64-unknown-linux-gnu-gcc -std=c99 -ffreestanding -mgeneral-regs-only -c print.c
aarch64-unknown-linux-gnu-ld -nostdlib -T link.lds -o kernel boot.o main.o liba.o uart.o print.o
aarch64-unknown-linux-gnu-objcopy -O binary kernel kernel8.img

## Common execution CLI##
# 1. Check the kernel processing: aarch64-unknown-linux-gnu-nm -n kernel
# 2. Inspect Binaries: aarch64-unknown-linux-gnu-readelf -S kernel,  aarch64-unknown-linux-gnu-nm kernel
# 3. Read ELF header: aarch64-unknown-linux-gnu-readelf -h kernel
# 3. disassemble the .img to code: aarch64-unknown-linux-gnu-objdump -d kernel