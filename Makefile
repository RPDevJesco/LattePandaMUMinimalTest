CC      := gcc
LD      := ld
OBJCOPY := objcopy

BUILD   := build

EFI_INC  := /usr/include/efi
EFI_LIB  := /usr/lib
EFI_CRT  := $(EFI_LIB)/crt0-efi-x86_64.o
EFI_LDS  := $(EFI_LIB)/elf_x86_64_efi.lds

CFLAGS  := -Wall -Wextra -O2                    \
            -ffreestanding -nostdlib             \
            -mno-red-zone -mno-sse -mno-sse2 -mno-mmx \
            -fpic                                \
            -I$(EFI_INC)                         \
            -I$(EFI_INC)/x86_64                  \
            -I.                                  \
            -Iui/core                            \
            -Iui/themes                          \
            -Iui/widgets                         \
            -DEFI_FUNCTION_WRAPPER               \
            -DFB_BUFFER_COUNT=1

LDFLAGS := -nostdlib -znocombreloc               \
            -T $(EFI_LDS)                        \
            -shared                              \
            -Bsymbolic                           \
            -L$(EFI_LIB)

SOURCES := efi_main.c            \
           framebuffer.c         \
           ui/widgets/ui_widgets.c

OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(SOURCES))
ELF     := $(BUILD)/BOOTX64.elf
EFI     := $(BUILD)/BOOTX64.EFI

.PHONY: all clean image

all: $(EFI)

$(BUILD):
	@mkdir -p $(BUILD) $(BUILD)/ui/widgets

$(BUILD)/%.o: %.c | $(BUILD)
	@echo "  CC     $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJECTS) | $(BUILD)
	@echo "  LD     $@"
	@$(LD) $(LDFLAGS) $(EFI_CRT) $(OBJECTS) \
		-o $@ -lefi -lgnuefi 2>&1 | grep -v "^$$" || true

$(EFI): $(ELF)
	@echo "  OBJCOPY $@"
	@$(OBJCOPY) \
		-j .text -j .sdata -j .data -j .dynamic \
		-j .dynsym -j .rel -j .rela -j .reloc \
		--target=efi-app-x86_64 \
		$< $@
	@ls -lh $@

clean:
	rm -rf $(BUILD)

IMAGE  := $(BUILD)/lp-test.img
IMG_MB := 64

image: $(EFI)
	@python3 mkimage.py $(EFI) $(IMAGE) $(IMG_MB)