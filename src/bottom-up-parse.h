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
 * It's complicated to create table for all operations(16x16 i guess), but it precedence table
 * I dont care about if i have plus or minus, in table they have the same markers, 
 */
Terminal token_to_table_elem(TokenTypes token);

/** @brief Precedence SA expression */
void botton_up_analyse(ADTStack *s, Token token);

/** @brief Shift marker action(routine)*/
void marker_shift(ADTStack *s, Token token);

/** @brief Equal marker action(routine)*/
void marker_equal(ADTStack *s, Token token);

/** @brief Reduce marker action(routine)*/
void marker_reduce(ADTStack *s);

#endif