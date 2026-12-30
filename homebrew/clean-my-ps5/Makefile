# CleanMyPS5 payload. Payload build needs ps5-payload-dev SDK:
# PS5_PAYLOAD_SDK=/path/to/sdk make
# Host tests need no SDK: make test
ELF := clean-my-ps5.elf
ifdef PS5_PAYLOAD_SDK
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
endif
CFLAGS := -Wall -Wextra -Werror -O2 -ffile-prefix-map=$(CURDIR)=.
LDFLAGS := -Wl,--build-id=none
LDLIBS := -lkernel_sys -lSceAppInstUtil
all: $(ELF)
$(ELF): main.c clean.c clean.h icon0.h
ifndef PS5_PAYLOAD_SDK
	$(error PS5_PAYLOAD_SDK is undefined; see README.md)
endif
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ main.c clean.c $(LDLIBS)
test: test_clean
	./test_clean
test_clean: test_clean.c clean.c clean.h
	cc -Wall -Wextra -Werror -O2 -o $@ test_clean.c clean.c
clean:
	rm -f $(ELF) test_clean
.PHONY: all test clean
