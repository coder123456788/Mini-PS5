include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
ELF := mini-ps5-km-pad.elf
all: $(ELF)
$(ELF): payload_main.c km_pad.c km_pad.h
	$(CC) -Wall -Wextra -Werror -O2 -Wl,--build-id=none -o $@ payload_main.c km_pad.c -lkernel_sys
