/**
 * @file parser.h
 * @brief Interface of the syntax analyzer (Parser) for the IFJ26 language.
 *
 * @author Daniil Bulgar <xbulgad00@stud.fit.vut.cz>
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-31
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "error.h"
#include "scanner.h"

/**
 * @brief Evaluates expr and returns its error code from the current function if it isn't ERR_OK
 * @param expr - expression that returns ErrorCode
 */
#define CHECK(expr)                                                                                                    \
    do {                                                                                                               \
        ErrorCode err = (expr);                                                                                        \
        if (err != ERR_OK) {                                                                                           \
            return err;                                                                                                \
        }                                                                                                              \
    } while (0)

/**
 * @brief Main parsing function, all the others are encapsulated
 * @details Parses the whole input file: prologue, function definitions and EOF.
 *          Checks that exactly one \@main function was declared.
 * @param[in] scanner Pointer to the initialized lexical analyzer
 * @param[out] node Root of the created AST (AST_PROGRAM)
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         ERR_UNDEFINED - \@main function is missing
 *         ERR_REDEFINITION - \@main function is declared more than once
 *         else - error from scanner or internal error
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
