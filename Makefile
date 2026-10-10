# All source files
# find - shell command-line utility to search and locate files
# -type f - list all files, exclude directories
# -name "*.c" - match files by pattern
# $(shell ..) - execute shell command
SRC_FILES = $(shell find src -type f \( -name "*.c" -o -name "*.h" \))

# Flags to clang-format file control
CLANG_FORMAT_ERRFLAG = --dry-run --Werror

.PHONY: format format-control

# In-place format file with chosen style
# -i - in-place(instant) format
format:
	clang-format $(CLANG_FORMAT_STYLE) -i $(SRC_FILES)

# clang-format file control
# return 0 in success, else - return 1
# dry-run - If set, do not actually make the formatting changes
# Werror  - If set, changes formatting warnings to errors
format-control:
	clang-format $(CLANG_FORMAT_ERRFLAG) $(SRC_FILES)
