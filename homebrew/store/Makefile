# Mini PS5 Store payload. Needs public ps5-payload-dev SDK:
#   PS5_PAYLOAD_SDK=/path/to/sdk LLVM_CONFIG=/usr/lib/llvm-18/bin/llvm-config make
ELF := mini-ps5-store.elf
ifdef PS5_PAYLOAD_SDK
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
endif
CFLAGS := -Wall -Wextra -Werror -O2 -ffile-prefix-map=$(CURDIR)=.
LDFLAGS := -Wl,--build-id=none
all: $(ELF)
$(ELF): main.c
ifndef PS5_PAYLOAD_SDK
	$(error PS5_PAYLOAD_SDK is undefined)
endif
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ main.c -lkernel_sys -lSceAppInstUtil
clean:
	rm -f $(ELF)
.PHONY: all clean
