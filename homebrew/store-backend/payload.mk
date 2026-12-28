include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
ELF := mini-ps5-store-backend.elf
all: $(ELF)
$(ELF): payload_main.c store_backend.c store_backend.h
	$(CC) -Wall -Wextra -Werror -O2 -Wl,--build-id=none -o $@ payload_main.c store_backend.c -lkernel_sys -lSceNet -lSceNetCtl -lSceSsl -lSceHttp2
