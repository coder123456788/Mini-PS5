# Host tests: make test. PS5 payload: PS5_PAYLOAD_SDK=... make payload
CFLAGS := -std=c11 -Wall -Wextra -Werror -O2
test: tests/test_store_backend
	./tests/test_store_backend
tests/test_store_backend: tests/test_store_backend.c store_backend.c store_backend.h
	cc $(CFLAGS) -o $@ tests/test_store_backend.c store_backend.c
payload:
	@test -n "$(PS5_PAYLOAD_SDK)" || { echo "PS5_PAYLOAD_SDK undefined"; exit 1; }
	$(MAKE) -f payload.mk
clean:
	rm -f tests/test_store_backend mini-ps5-store-backend.elf
.PHONY: test payload clean
