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
#include "stack-data.h"

/** @brief Terminal symbols used in the precedence table */
typedef enum {
    TERM_UNARY,   // Unary(-)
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
 * @brief Performs one step of precedence analysis for an input token.
 * @details Compares the topmost terminal on the stack with the input token,
 * then applies the corresponding shift, equal, reduce, or error action.
 * @param s Stack used by the precedence parser; it may be modified.
 * @param token Current input token.
 */
void botton_up_analyse(ADTStack* s, Token token);
void botton_up_analyse(ADTStack* s, Token token);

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
void marker_reduce(ADTStack* s);

#endif