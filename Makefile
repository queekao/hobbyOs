CC      = aarch64-unknown-linux-gnu-gcc
LD      = aarch64-unknown-linux-gnu-ld
OBJCOPY = aarch64-unknown-linux-gnu-objcopy

BOARD ?= pi3
PI3_TARGET ?= qemu
DISK_IMAGE ?= ../Image/disk.img
ifeq ($(BOARD),pi3)
BOARD_DEFINE = BOARD_PI3
ifeq ($(PI3_TARGET),real)
BOARD_DEFINE += BOARD_PI3_REAL
else ifneq ($(PI3_TARGET),qemu)
$(error Unsupported PI3_TARGET '$(PI3_TARGET)'. Use PI3_TARGET=qemu or PI3_TARGET=real)
endif
else ifeq ($(BOARD),pi4)
BOARD_DEFINE = BOARD_PI4
else ifeq ($(BOARD),pi5)
BOARD_DEFINE = BOARD_PI5
else
$(error Unsupported BOARD '$(BOARD)'. Use BOARD=pi3, BOARD=pi4, or BOARD=pi5)
endif

CFLAGS  = -std=c99 -ffreestanding -mgeneral-regs-only -Iinclude $(addprefix -D,$(BOARD_DEFINE)) -MMD -MP
ASFLAGS = -Iinclude $(addprefix -D,$(BOARD_DEFINE)) -MMD -MP
LDFLAGS = -nostdlib -T link.lds

C_SRCS := $(shell find src -name "*.c")
ALL_S_SRCS := $(shell find arch -name "*.S")
MMU_COMMON_SRC := arch/mmu/mmu.S
MMU_SRCS := $(wildcard arch/mmu/*.S)
MMU_BOARD_SRCS := $(wildcard arch/mmu/mmu_pi*.S)
ifeq ($(BOARD),pi3)
MMU_BOARD_SRC := arch/mmu/mmu_pi3.S
else ifeq ($(BOARD),pi4)
MMU_BOARD_SRC := arch/mmu/mmu_pi4.S
else ifeq ($(BOARD),pi5)
MMU_BOARD_SRC := arch/mmu/mmu_pi5.S
else
$(error No MMU implementation for BOARD=$(BOARD))
endif
S_SRCS := $(filter-out $(MMU_SRCS),$(ALL_S_SRCS)) $(MMU_COMMON_SRC) $(MMU_BOARD_SRC)
S_OBJS := $(S_SRCS:.S=.o)

BOOT_OBJ := arch/boot.o # boot.o file must be first
OBJS := $(BOOT_OBJ) $(filter-out $(BOOT_OBJ),$(S_OBJS)) $(C_SRCS:.c=.o)
DEPFILES := $(OBJS:.o=.d)

-include $(DEPFILES)

all: kernel8.img

kernel: $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^

kernel8.img: kernel $(DISK_IMAGE) FORCE
	$(OBJCOPY) -O binary $< "$@.tmp"
	cat "$(DISK_IMAGE)" >> "$@.tmp"
	mv "$@.tmp" "$@"
FORCE:

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.S
	$(CC) $(ASFLAGS) -x assembler-with-cpp -c $< -o $@

clean:
	find . -type f -name "*.o" -delete
	find . -type f -name "*.d" -delete
	rm -f  kernel kernel8.img

.PHONY: all clean FORCE
