/**
 * @file bottom-up-parse.h
 * @brief Represent tokens as terminals for bottom-up parsing, defines the precedence table
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-15
 */

#include "stack-data.h"

/** @brief Terminal symbols used in the precedence table */
typedef enum {
    TERM_UNARY,   // Unary(+), Unary(-)
    TERM_MULDIV,  // *, /
    TERM_ADDSUB,  // +, -
    TERM_LOGCOMP, // <, <=, >, =>, ==, !=
    TERM_ID,      // i
    TERM_LPAREN,  // (
    TERM_RPAREN,  //  )
    TERM_DL,      /* pseudotoken $, can be interpredt as a
                   * init stack value or end of token flow */
} Terminal;

/**
 * @brief Token to terminal convert function
 * @note For bottom-up analysis, constants and variables are treated as identifiers.
 * As described in the precedence table notes, it is not necessary to have a
 * separate representation for every token type.
 * For bottom-up parsing only operator precedence matters.
 */
Terminal token_to_term(TokenTypes token);
