CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2

# Windows (MinGW) adds .exe automatically via EXE override:
#   mingw32-make EXE=.exe
EXE ?=
APP := ps5-research-starter$(EXE)
TEST := test_app$(EXE)

all: $(APP)

$(APP): src/main.c src/app.c src/app.h
	$(CC) $(CFLAGS) -o $@ src/main.c src/app.c

$(TEST): tests/test_app.c src/app.c src/app.h
	$(CC) $(CFLAGS) -o $@ tests/test_app.c src/app.c

test: $(TEST)
	./$(TEST)

run: $(APP)
	./$(APP)

clean:
	rm -f $(APP) $(TEST) ps5-research-starter test_app

.PHONY: all test run clean
