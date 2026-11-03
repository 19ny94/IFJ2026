#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"
#include "error.h"

// Macros for prettier return checks
#define CHECK(expr) \
    do { \
        ERROR_CODE err = (expr); \
        if (err != ERR_OK) { \
            return err; \
        } \
    } while (0)

/**
 * @brief main parsing function, all the others are incapsulated
 * @details parses whole input file
 */
ERROR_CODE parse_program();

#endif
