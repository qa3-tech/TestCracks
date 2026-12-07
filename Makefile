# Same tasks as tusk.yml (build, test, sanitize, tsan, clean, dist), plus
# check: the compiler matrix CI runs. Like Tusk, CC and STANDARD can be set
# from the environment or the command line: make test CC=clang STANDARD=c11
NAME     := testcracks
VERSION  ?= 0.0.0

ifeq ($(origin CC),default)
CC := gcc
endif
STANDARD ?= c99
WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Werror
CFLAGS   := -std=$(STANDARD) $(WARNINGS) -g -pthread -Iinclude
SANITIZE := -std=c11 -g -fno-omit-frame-pointer -pthread -Iinclude
LDLIBS   := -lm

BUILD    := build
LIBRARY  := src/testcracks.c
HEADERS  := include/testcracks.h tests/testcracks_tests.h
TESTS    := $(wildcard tests/*.c)
SAMPLE   := examples/sample_tests.c

DIST_NAME  := $(NAME)-$(VERSION)
DIST_FILES := include src examples tests LICENSE readme.adoc

# make check builds and runs the self-tests and the sample with every
# compiler and standard below: as C, then as C++ linked to the C library.
# Override the lists for the machine: make check CHECK_CC="gcc-14 clang-18"
CHECK_CC            ?= gcc clang
CHECK_CXX           ?= g++ clang++
CHECK_STANDARDS     ?= c99 c11 c17 c2x
CHECK_CXX_STANDARDS ?= c++98 c++11 c++17 c++20
CHECK_DIR           := $(BUILD)/check

.PHONY: all build test sanitize tsan check clean dist

all: $(BUILD)/sample_tests $(BUILD)/testcracks_tests

build: all

$(BUILD)/sample_tests: $(SAMPLE) $(LIBRARY) $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(SAMPLE) $(LIBRARY) $(LDLIBS)

$(BUILD)/testcracks_tests: $(TESTS) $(LIBRARY) $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(TESTS) $(LIBRARY) $(LDLIBS)

test: all
	./$(BUILD)/testcracks_tests
	./$(BUILD)/testcracks_tests --parallel
	./$(BUILD)/sample_tests

sanitize:
	@mkdir -p $(BUILD)
	$(CC) $(SANITIZE) -fsanitize=address,undefined -o $(BUILD)/testcracks_tests_sanitized $(TESTS) $(LIBRARY) $(LDLIBS)
	$(CC) $(SANITIZE) -fsanitize=address,undefined -o $(BUILD)/sample_tests_sanitized $(SAMPLE) $(LIBRARY) $(LDLIBS)
	./$(BUILD)/testcracks_tests_sanitized --parallel
	./$(BUILD)/sample_tests_sanitized --parallel

tsan:
	@mkdir -p $(BUILD)
	$(CC) $(SANITIZE) -fsanitize=thread -o $(BUILD)/testcracks_tests_tsan $(TESTS) $(LIBRARY) $(LDLIBS)
	$(CC) $(SANITIZE) -fsanitize=thread -o $(BUILD)/sample_tests_tsan $(SAMPLE) $(LIBRARY) $(LDLIBS)
	./$(BUILD)/testcracks_tests_tsan --parallel
	./$(BUILD)/sample_tests_tsan --parallel

# Each line prints "compiler standard ok"; any warning, failed test or
# missing compiler stops the run with its output.
check:
	@mkdir -p $(CHECK_DIR)
	@set -e; for compiler in $(CHECK_CC); do for standard in $(CHECK_STANDARDS); do \
	  printf '%-14s %-8s ' "$$compiler" "$$standard"; \
	  $$compiler -std=$$standard $(WARNINGS) -g -pthread -Iinclude -o $(CHECK_DIR)/tests $(TESTS) $(LIBRARY) $(LDLIBS); \
	  $$compiler -std=$$standard $(WARNINGS) -g -pthread -Iinclude -o $(CHECK_DIR)/sample $(SAMPLE) $(LIBRARY) $(LDLIBS); \
	  $(CHECK_DIR)/tests --parallel > $(CHECK_DIR)/run.log || { cat $(CHECK_DIR)/run.log; exit 1; }; \
	  $(CHECK_DIR)/sample > $(CHECK_DIR)/run.log || { cat $(CHECK_DIR)/run.log; exit 1; }; \
	  echo ok; \
	done; done
	@$(CC) $(CFLAGS) -c -o $(CHECK_DIR)/testcracks.o $(LIBRARY)
	@set -e; for compiler in $(CHECK_CXX); do for standard in $(CHECK_CXX_STANDARDS); do \
	  printf '%-14s %-8s ' "$$compiler" "$$standard"; \
	  $$compiler -std=$$standard $(WARNINGS) -g -pthread -Iinclude -x c++ -o $(CHECK_DIR)/tests $(TESTS) -x none $(CHECK_DIR)/testcracks.o $(LDLIBS); \
	  $$compiler -std=$$standard $(WARNINGS) -g -pthread -Iinclude -x c++ -o $(CHECK_DIR)/sample $(SAMPLE) -x none $(CHECK_DIR)/testcracks.o $(LDLIBS); \
	  $(CHECK_DIR)/tests --parallel > $(CHECK_DIR)/run.log || { cat $(CHECK_DIR)/run.log; exit 1; }; \
	  $(CHECK_DIR)/sample > $(CHECK_DIR)/run.log || { cat $(CHECK_DIR)/run.log; exit 1; }; \
	  echo ok; \
	done; done

clean:
	rm -rf $(BUILD) $(DIST_NAME) $(DIST_NAME).tar.xz

dist: clean
	mkdir -p $(DIST_NAME)
	cp -r $(DIST_FILES) $(DIST_NAME)/
	tar -cJf $(DIST_NAME).tar.xz $(DIST_NAME)
	rm -rf $(DIST_NAME)
	@echo "Created $(DIST_NAME).tar.xz"
