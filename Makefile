# All files name
ALL_FILES = src/adt-stack.c src/adt-stack.h

# Style for clang-format
CLANG_FORMAT_STYLE = -style=LLVM

# Flags to clang-format file control
CLANG_FORMAT_ERRFLAG = --dry-run --Werror

.PHONY: format format-control

# In-place format file with chosen style
# -i - in-place(instant) format
format:
	clang-format $(CLANG_FORMAT_STYLE) -i $(ALL_FILES)

# clang-format file control
# return 0 in success, else - return 1
# dry-run - If set, do not actually make the formatting changes
# Werror  - If set, changes formatting warnings to errors
format-control:
	clang-format $(CLANG_FORMAT_ERRFLAG) $(ALL_FILES)
