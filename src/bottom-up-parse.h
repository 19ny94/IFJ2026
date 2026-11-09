/**
 * @file bottom-up-parse.h
 * @brief Represent tokens as terminals for bottom-up parsing, defines the precedence table
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-15
 */

#ifndef BOTTOM_UP_PARSE_H
#define BOTTOM_UP_PARSE_H

#include "adt-stack.h"
#include "error.h"
#include "stack-data.h"

/** @brief Terminal symbols used in the precedence table */
typedef enum {
    TERM_UNARY,  // Unary(-)
    TERM_MULDIV, // *, /
    TERM_ADDSUB, // +, -
    TERM_REL,    // <, <=, >, =>
    TERM_EQ,     // ==, !=
    TERM_ID,     // i
    TERM_LPAREN, // (
    TERM_RPAREN, //  )
    TERM_DL,     /* pseudotoken $, can be interpredt as a
                  * init stack value or end of token flow */
} Terminal;

/**
 * @brief Checks whether the top of the parser stack allows a unary minus.
 * @param s Stack representing the already processed part of the expression.
 * @return true if a unary minus can appear next; false if a left operand is
 *         already present.
 */
bool stack_expects_unary(ADTStack* s);

/**
 * @brief Maps a scanner token to its precedence-table terminal category.
 * @details Groups tokens with the same precedence, such as + and -.
 * @param token Token type produced by the scanner.
 * @return The corresponding terminal category used in the precedence table.
 */
Terminal token_to_precedence_terminal(TokenTypes token);

/**
 * @brief Precedence syntax analysis of one expression.
 * @details The parser passes control here when an expression is expected.
 *          Function reads tokens by itself and applies shift, equal and reduce
 *          actions from the precedence table, until the end of expression.
 *
 *          End of expression is any token that can't be a part of it
 *          (e.g. "then", new line, EOF) - it is converted to the $ terminal.
 *          This token is not consumed and is returned back to the parser.
 *
 *          New lines inside parentheses are optional and skipped,
 *          new line outside parentheses ends the expression.
 *
 * @param token - in:  first token of the expression (already read by the parser)
 *                out: first token after the expression
 * @return ERR_OK     - if expression is correct
 *         ERR_SYNTAX - if expression is missing or incorrect
 */
ERROR_CODE expression_parse(Token* token, Scanner* scanner);

/**
 * @brief Shift marker action(routine)
 * @param s - Stack structure
 * @param token - Input token from scanner
 */
void marker_shift(ADTStack* s, Token token);

/**
 * @brief Equal marker action(routine)
 * @param s - Stack structure
 * @param token - Input token from scanner
 */
void marker_equal(ADTStack* s, Token token);

/**
 * @brief Reduce marker action(routine)
 * @param s - Stack structure
 */
bool marker_reduce(ADTStack* s);

#endif
