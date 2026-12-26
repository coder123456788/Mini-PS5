CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2
EXE ?=
APP := mini-ps5-starter$(EXE)
TEST_APP := test_app$(EXE)
TEST_FW := test_framework$(EXE)
LIB_SRC := src/app.c src/log.c src/config.c src/input.c src/fb.c
HEADERS := src/app.h src/log.h src/config.h src/input.h src/fb.h

all: $(APP)

$(APP): src/main.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ src/main.c $(LIB_SRC)

$(TEST_APP): tests/test_app.c src/app.c src/app.h
	$(CC) $(CFLAGS) -o $@ tests/test_app.c src/app.c

$(TEST_FW): tests/test_framework.c $(LIB_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_framework.c $(LIB_SRC)

test: $(TEST_APP) $(TEST_FW)
	./$(TEST_APP)
	./$(TEST_FW)

run: $(APP)
	./$(APP)

clean:
	rm -f $(APP) $(TEST_APP) $(TEST_FW) mini-ps5-starter test_app test_framework

.PHONY: all test run clean
