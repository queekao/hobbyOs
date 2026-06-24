CC      = aarch64-unknown-linux-gnu-gcc
LD      = aarch64-unknown-linux-gnu-ld
OBJCOPY = aarch64-unknown-linux-gnu-objcopy

BOARD ?= pi3

ifeq ($(BOARD),pi3)
BOARD_DEFINE = BOARD_PI3
else ifeq ($(BOARD),pi4)
BOARD_DEFINE = BOARD_PI4
else ifeq ($(BOARD),pi5)
BOARD_DEFINE = BOARD_PI5
else
$(error Unsupported BOARD '$(BOARD)'. Use BOARD=pi3, BOARD=pi4, or BOARD=pi5)
endif

CFLAGS  = -std=c99 -ffreestanding -mgeneral-regs-only -Iinclude -D$(BOARD_DEFINE)
ASFLAGS = -Iinclude -D$(BOARD_DEFINE)
LDFLAGS = -nostdlib -T link.lds

C_SRCS := $(shell find src -name "*.c")
S_SRCS := $(shell find arch -name "*.s")

BOOT_OBJ := arch/boot.o # boot.o file must be first
OBJS := $(BOOT_OBJ) $(filter-out $(BOOT_OBJ),$(S_SRCS:.s=.o)) $(C_SRCS:.c=.o)

all: kernel8.img

kernel: $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^

kernel8.img: kernel
	$(OBJCOPY) -O binary $< $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.s
	$(CC) $(ASFLAGS) -x assembler-with-cpp -c $< -o $@

clean:
	find . -type f -name "*.o" -delete
	rm -f  kernel kernel8.img

.PHONY: all clean
