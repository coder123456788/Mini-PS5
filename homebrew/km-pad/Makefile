CFLAGS := -std=c11 -Wall -Wextra -Werror -O2
test: tests/test_km_pad
	./tests/test_km_pad
tests/test_km_pad: tests/test_km_pad.c km_pad.c km_pad.h
	cc $(CFLAGS) -o $@ tests/test_km_pad.c km_pad.c
payload:
	@test -n "$(PS5_PAYLOAD_SDK)" || { echo "PS5_PAYLOAD_SDK undefined"; exit 1; }
	$(MAKE) -f payload.mk
clean:
	rm -f tests/test_km_pad mini-ps5-km-pad.elf
.PHONY: test payload clean
