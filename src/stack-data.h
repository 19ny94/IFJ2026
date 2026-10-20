/**
 * @file stack-data.h
 * @brief Cell stack data definition
 * @detail Stack can store three different
 * types of symbols (terminal, nonterminal, and marker)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-14
 */

#ifndef STACK_DATA_H
#define STACK_DATA_H

#include "scanner.h" /* scanner header provides token types*/
#include <stdbool.h>

/* On the stack top there can be 3 different things
   - terminal    - a, represent token
   - nonterminal - E, reduction result */
typedef enum { S_TERMINAL, S_NONTERMINAL } SymType;

/* One stack cell can hold three different kinds of symbols */
typedef struct {
    SymType symbol;
    TokenTypes token;
    bool shift_marker;
} SData;

#endif