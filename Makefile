# All source files
# find - shell command-line utility to search and locate files
# -type f - list all files, exclude directories
# -name "*.c" - match files by pattern
# $(shell ..) - execute shell command
SRC_FILES = $(shell find src -type f \( -name "*.c" -o -name "*.h" \))

# Target executable file
TARGET = ifj26

# All .c files
C_FILES= $(shell find src -type f \( -name "*.c" \))

# Compiler
CC = gcc

# Compiler flags
# -Wall 	- general warnings
# -Wextra 	- additional warnings
# -pedantic - strictly follow the language standard
FLAGS = -Wall -Wextra -pedantic

# Build directory
BUILD = build

# Name of the compiler executable
TARGET = ifj26

# src/a/b.c -> build/a/b.o
OBJ_FILES = $(patsubst src/%.c,$(BUILD)/%.o,$(C_FILES))

# Flags to clang-format file control
CLANG_FORMAT_ERRFLAG = --dry-run --Werror

.PHONY: all objects test format format-control clean

# build the executable file
all: $(TARGET)

# Link all object files into one executable
# $^ - all prerequisites (.o files), $@ - target
$(TARGET): $(OBJ_FILES)
	$(CC) $(FLAGS) $^ -o $@

# Build the compiler first, then run all tests from tests/
# -v - print every test with its result
test: $(TARGET)
	pytest -v run_test.py

# In-place format file with chosen style
# -i - in-place(instant) format

# Compile every .c into its own .o inside build/
objects: $(OBJ_FILES)

# One rule for all files:
# $< - source (.c), $@ - target (.o)
# -MMD -MP - generate .d files so make rebuilds when a header changes
$(BUILD)/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(FLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf $(BUILD) $(TARGET)

format:
	clang-format $(CLANG_FORMAT_STYLE) -i $(SRC_FILES)

# clang-format file control
# return 0 in success, else - return 1
# dry-run - If set, do not actually make the formatting changes
# Werror  - If set, changes formatting warnings to errors
format-control:
	clang-format $(CLANG_FORMAT_ERRFLAG) $(SRC_FILES)

# Rebuild objects when included headers change
# "-" - do not fail when .d files do not exist yet (first build)
-include $(OBJ_FILES:.o=.d)
