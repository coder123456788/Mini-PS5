CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2
EXE ?=
APP := mini-ps5-starter$(EXE)
TEST_APP := test_app$(EXE)
TEST_FW := test_framework$(EXE)
TEST_PLAT := test_platform$(EXE)
TEST_BOOT := test_bootmedia$(EXE)
LIB_SRC := src/app.c src/log.c src/config.c src/input.c src/fb.c src/platform.c src/hwinfo.c src/bootmedia.c
HEADERS := src/app.h src/log.h src/config.h src/input.h src/fb.h src/platform.h src/hwinfo.h src/bootmedia.h

all: $(APP)

$(APP): src/main.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ src/main.c $(LIB_SRC)

$(TEST_APP): tests/test_app.c src/app.c src/app.h
	$(CC) $(CFLAGS) -o $@ tests/test_app.c src/app.c

$(TEST_FW): tests/test_framework.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_framework.c $(LIB_SRC)

$(TEST_PLAT): tests/test_platform.c src/platform.c src/hwinfo.c src/platform.h src/hwinfo.h
	$(CC) $(CFLAGS) -o $@ tests/test_platform.c src/platform.c src/hwinfo.c

$(TEST_BOOT): tests/test_bootmedia.c src/bootmedia.c src/bootmedia.h
	$(CC) $(CFLAGS) -o $@ tests/test_bootmedia.c src/bootmedia.c

test: $(TEST_APP) $(TEST_FW) $(TEST_PLAT) $(TEST_BOOT)
	./$(TEST_APP)
	./$(TEST_FW)
	./$(TEST_PLAT)
	./$(TEST_BOOT)

run: $(APP)
	./$(APP)

clean:
	rm -f $(APP) $(TEST_APP) $(TEST_FW) $(TEST_PLAT) $(TEST_BOOT) mini-ps5-starter test_app test_framework test_platform test_bootmedia

.PHONY: all test run clean
