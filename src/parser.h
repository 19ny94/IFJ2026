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

/* AI use:
 * Used prompt: «Write a comment for ErrorCode advance(void)»*/

/**
 * @brief Moves parser to the next token.
 * @details Parser keeps two tokens: current_token and next_token (lookahead).
 *          next_token becomes current_token, new next_token is read from scanner.
 *          Text of every token is copied (strdup), so reading from scanner
 *          does not overwrite it. Used by parser and by PSA, so all tokens
 *          are read in one place.
 *
 * @return ERR_OK on success, error code from scanner otherwise.
 */
ErrorCode advance(void);

#endif
