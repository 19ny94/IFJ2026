/**
 * @file bottom-up-parse.c
 * @brief Functions to provide bottom-up parsing, conversion token to terminal
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-15
 */
#include "bottom-up-parse.h"
#include "scanner.h"

Terminal token_to_term(TokenTypes token) {
    switch (token) {
    case TOKEN_ID:
    case TOKEN_INT:
    case TOKEN_FLOAT:
        return TERM_ID;
    case TOKEN_UNARY_PLUS:
    case TOKEN_UNARY_MINUS:
        return TERM_UNARY;
    case TOKEN_MUL:
    case TOKEN_DIV:
        return TERM_MULDIV;
    case TOKEN_ADD:
    case TOKEN_SUB:
        return TERM_ADDSUB;
    case TOKEN_L:
    case TOKEN_LE:
    case TOKEN_G:
    case TOKEN_GE:
    case TOKEN_EQ:
    case TOKEN_NEQ:
        return TERM_LOGCOMP;
    case TOKEN_LPAREN:
        return TERM_LPAREN;
    case TOKEN_RPAREN:
        return TERM_RPAREN;
    default:
        return TERM_DL;
    }
}