/**
 * @file bottom-up-parse.h
 * @brief Represent tokens as terminals for bottom-up parsing, defines the precedence table
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-15
 */

#ifndef BOTTOM_UP_PARSE_H
#define BOTTOM_UP_PARSE_H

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
 * @brief Enum defining relations for the precedence table.
 * @note Some combinations are impossible in valid syntax (for example, if we have 'i'
 * on top of the stack and receive another 'i' as the next token).
 * For these cases, M_X is defined as an error or unwanted behavior.
 */
typedef enum { M_SHIFT, M_REDUCE, M_EQ, M_X } PreTbMarkers;

/**
 * @brief Token to terminal convert function
 * @note For bottom-up analysis, constants and variables are treated as identifiers.
 * As described in the precedence table notes, it is not necessary to have a
 * separate representation for every token type.
 * For bottom-up parsing only operator precedence matters.
 */
Terminal token_to_terminal(TokenTypes token);

#endif