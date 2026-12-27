# Mini PS5 homebrew payload.
#
# Payload build needs the public ps5-payload-dev SDK, pinned in
# README.md. Point PS5_PAYLOAD_SDK at that checkout and pin the
# LLVM version through LLVM_CONFIG (the SDK wrapper otherwise
# picks the newest llvm-config on PATH):
#
#   PS5_PAYLOAD_SDK=/path/to/sdk \
#   LLVM_CONFIG=/usr/lib/llvm-18/bin/llvm-config make
#
# Host tests need no SDK: make test

ELF := mini-ps5-payload.elf

ifdef PS5_PAYLOAD_SDK
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
endif

CFLAGS := -Wall -Wextra -Werror -O2 \
          -ffile-prefix-map=$(CURDIR)=. \
          -ffile-prefix-map=$(PS5_PAYLOAD_SDK)=/ps5-payload-sdk
LDFLAGS := -Wl,--build-id=none
LDLIBS := -lkernel_sys

all: $(ELF)

$(ELF): main.c report.c report.h
ifndef PS5_PAYLOAD_SDK
	$(error PS5_PAYLOAD_SDK is undefined; see README.md)
endif
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ main.c report.c $(LDLIBS)

test: test_report
	./test_report

test_report: test_report.c report.c report.h
	cc -Wall -Wextra -Werror -O2 -o $@ test_report.c report.c

clean:
	rm -f $(ELF) test_report

.PHONY: all test clean
