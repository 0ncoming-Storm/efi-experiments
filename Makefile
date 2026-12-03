CC      = clang
SRC_DIR = src
TARGET  = main.efi

CFLAGS  = -target x86_64-unknown-windows \
          -Iuefi \
          -ffreestanding \
          -fshort-wchar \
          -mno-red-zone \
          -Wall -O3

LDFLAGS = -fuse-ld=lld \
          -nodefaultlibs \
          -Wl,-nodefaultlib \
          -Wl,-entry:uefi_init \
          -Wl,-subsystem:efi_application

# Dynamically gather ALL .c files in your src directory
ENGINE_SRCS = $(wildcard $(SRC_DIR)/**/*.c) $(wildcard $(SRC_DIR)/*.c)

# Gather and filter the UEFI framework files just like before
ALL_FRAMEWORK_SRCS = $(wildcard uefi/*.c)
FRAMEWORK_SRCS = $(filter-out uefi/crt_aarch64.c uefi/crt_riscv64.c, $(ALL_FRAMEWORK_SRCS))

.PHONY: all clean

all: $(TARGET)

# The target now relies on both your modular engine files and the framework
$(TARGET): $(ENGINE_SRCS) $(FRAMEWORK_SRCS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@
	@echo "Built $@ successfully. Verifying structure:"
	@file $(TARGET)

clean:
	rm -f $(TARGET)
