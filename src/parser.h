#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "error.h"
#include "scanner.h"

// Macros for prettier return checks
#define CHECK(expr)                                                                                                    \
    do {                                                                                                               \
        ErrorCode err = (expr);                                                                                        \
        if (err != ERR_OK) {                                                                                           \
            return err;                                                                                                \
        }                                                                                                              \
    } while (0)

/**
 * @brief main parsing function, all the others are incapsulated
 * @details parses whole input file
 */
ErrorCode parse_program(Scanner* scanner, ASTNode** node);

#endif
