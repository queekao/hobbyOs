aarch64-unknown-linux-gnu-gcc -c syscall.S -o syscall.o
aarch64-unknown-linux-gnu-gcc -std=c99 -ffreestanding -mgeneral-regs-only -c print.c
aarch64-unknown-linux-gnu-ar rcs lib.a print.o syscall.o # rcs means create the library and replace the old files with the library