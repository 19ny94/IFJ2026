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
 * @brief Checks whether a stack item matches a symbol in a precedence rule.
 *
 * @details A precedence rule describes the expected handle using abstract
 * grammar symbols such as an expression (`PSA_EXP`), an operand (`PSA_ID`),
 * or an operator category (`PSA_ADD`, `PSA_MUL`, `PSA_LOGCOMP`).
 * This function compares one stack item with one such grammar symbol.
 *
 * `PSA_EXP` matches a stack item marked as `S_NONTERMINAL`. The other grammar
 * symbols match terminal stack items (`S_TERMINAL`) whose token type belongs
 * to the corresponding category. For example, `PSA_ADD` matches either
 * `TOKEN_ADD` or `TOKEN_SUB`.
 *
 * Markers and other non-terminal items do not match terminal grammar symbols.
 *
 * @param item Stack item to check.
 * @param expected Grammar symbol expected at this position in the rule.
 * @return `true` if the stack item matches the expected grammar symbol;
 *         `false` otherwise.
 */
static bool matches_rule_symbol(SData item, Precedence_grammar expected);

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
bool marker_reduce(ADTStack* s);

#endif