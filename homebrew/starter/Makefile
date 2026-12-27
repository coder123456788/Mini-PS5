CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2
EXE ?=
APP := mini-ps5-starter$(EXE)
TOOL_BOOT := bootmedia_check$(EXE)
TOOL_HW := hwcompat_check$(EXE)
TOOL_ELF := elf_check$(EXE)
TOOLS := $(TOOL_BOOT) $(TOOL_HW) $(TOOL_ELF)
TEST_APP := test_app$(EXE)
TEST_FW := test_framework$(EXE)
TEST_PLAT := test_platform$(EXE)
TEST_BOOT := test_bootmedia$(EXE)
TEST_HW := test_hwcompat$(EXE)
TEST_CLI := test_cli$(EXE)
TEST_ELF := test_elfcheck$(EXE)
TEST_AD := test_arena_diag$(EXE)
LIB_SRC := src/app.c src/log.c src/config.c src/input.c src/fb.c src/platform.c src/hwinfo.c src/bootmedia.c src/hwcompat.c src/elfcheck.c src/arena.c src/diag.c
HEADERS := src/app.h src/log.h src/config.h src/input.h src/fb.h src/platform.h src/hwinfo.h src/bootmedia.h src/hwcompat.h src/elfcheck.h src/arena.h src/diag.h

all: $(APP)

$(APP): src/main.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ src/main.c $(LIB_SRC)

tools: $(TOOLS)

$(TOOL_BOOT): tools/bootmedia_check.c src/bootmedia.c src/bootmedia.h
	$(CC) $(CFLAGS) -o $@ tools/bootmedia_check.c src/bootmedia.c

$(TOOL_HW): tools/hwcompat_check.c src/hwcompat.c src/hwinfo.c src/platform.c src/hwcompat.h src/hwinfo.h src/platform.h
	$(CC) $(CFLAGS) -o $@ tools/hwcompat_check.c src/hwcompat.c src/hwinfo.c src/platform.c

$(TOOL_ELF): tools/elf_check.c src/elfcheck.c src/elfcheck.h
	$(CC) $(CFLAGS) -o $@ tools/elf_check.c src/elfcheck.c

$(TEST_ELF): tests/test_elfcheck.c src/elfcheck.c src/elfcheck.h
	$(CC) $(CFLAGS) -o $@ tests/test_elfcheck.c src/elfcheck.c

$(TEST_AD): tests/test_arena_diag.c src/arena.c src/diag.c src/arena.h src/diag.h
	$(CC) $(CFLAGS) -o $@ tests/test_arena_diag.c src/arena.c src/diag.c

$(TEST_APP): tests/test_app.c src/app.c src/app.h
	$(CC) $(CFLAGS) -o $@ tests/test_app.c src/app.c

$(TEST_FW): tests/test_framework.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_framework.c $(LIB_SRC)

$(TEST_PLAT): tests/test_platform.c src/platform.c src/hwinfo.c src/platform.h src/hwinfo.h
	$(CC) $(CFLAGS) -o $@ tests/test_platform.c src/platform.c src/hwinfo.c

$(TEST_BOOT): tests/test_bootmedia.c src/bootmedia.c src/bootmedia.h
	$(CC) $(CFLAGS) -o $@ tests/test_bootmedia.c src/bootmedia.c

$(TEST_HW): tests/test_hwcompat.c src/hwcompat.c src/hwinfo.c src/platform.c src/hwcompat.h src/hwinfo.h src/platform.h
	$(CC) $(CFLAGS) -o $@ tests/test_hwcompat.c src/hwcompat.c src/hwinfo.c src/platform.c

$(TEST_CLI): tests/test_cli.c
	$(CC) $(CFLAGS) -o $@ tests/test_cli.c

test: $(TEST_APP) $(TEST_FW) $(TEST_PLAT) $(TEST_BOOT) $(TEST_HW) $(TEST_CLI) $(TEST_ELF) $(TEST_AD) $(TOOLS)
	./$(TEST_APP)
	./$(TEST_FW)
	./$(TEST_PLAT)
	./$(TEST_BOOT)
	./$(TEST_HW)
	./$(TEST_CLI)
	./$(TEST_ELF)
	./$(TEST_AD)

run: $(APP)
	./$(APP)

clean:
	rm -f $(APP) $(TOOLS) $(TEST_APP) $(TEST_FW) $(TEST_PLAT) $(TEST_BOOT) $(TEST_HW) $(TEST_CLI) $(TEST_ELF) $(TEST_AD) mini-ps5-starter bootmedia_check hwcompat_check elf_check test_app test_framework test_platform test_bootmedia test_hwcompat test_cli test_elfcheck test_arena_diag

.PHONY: all tools test run clean
