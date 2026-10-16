/**
 * @file bottom-up-parse.c
 * @brief Functions to provide bottom-up parsing, conversion token to terminal
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-15
 */
#include "bottom-up-parse.h"
#include "scanner.h"

#define NUMB_OF_TERM 8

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

/**
 * @note Design evolution of the precedence table:
 * Initially, the table was designed as a 16x16 matrix to handle every operation individually.
 * Over time, it became clear that operations sharing the same precedence and associativity
 * could be grouped into compact categories.
 *
 * This approach significantly simplifies the table, making it more readable and maintainable.
 * Since the AST is constructed using the original input tokens, representing every token variant
 * as a distinct precedence terminal is unnecessary. Furthermore, grouping makes it straightforward
 * to preserve syntactic properties such as left-associativity.
 *
 * Precedence table:
 *        Unary    MULDIV    ADDSUB    LOGCOMP    (    )    i    $
 * Unary    <         >        >          >       <    >    <    >
 * MULDIV   <         >        >          >       <    >    <    >
 * ADDSUB   <         <        >          >       <    >    <    >
 * LOGCOMP  <         <        <          X       <    >    <    >
 * (        <         <        <          <       <    =    <    X
 * )        >         >        >          >       X    >    X    >
 * i        >         >        >          >       X    >    X    >
 * $        <         <        <          <       <    X    <    X
 * The precedence table is declared as `static const` because
 * it is intended for internal use exclusively within this translation unit.
 * Since bottom-up expression parsing is encapsulated here, there is no need
 * to expose the table globally.
 */
static const PreTbMarkers precedence_table[NUMB_OF_TERM][NUMB_OF_TERM] = {
    /*             Unary     MULDIV    ADDSUB    LOGCOMP   LPAREN   RPAREN    i        $       */
    /*Unary */ {M_SHIFT, M_REDUCE, M_REDUCE, M_REDUCE, M_SHIFT, M_REDUCE, M_SHIFT, M_REDUCE},
    /*MULDIV*/ {M_SHIFT, M_REDUCE, M_REDUCE, M_REDUCE, M_SHIFT, M_REDUCE, M_SHIFT, M_REDUCE},
    /*ADDSUB*/ {M_SHIFT, M_SHIFT, M_REDUCE, M_REDUCE, M_SHIFT, M_REDUCE, M_SHIFT, M_REDUCE},
    /*LOGCOM*/ {M_SHIFT, M_SHIFT, M_SHIFT, M_X, M_SHIFT, M_REDUCE, M_SHIFT, M_REDUCE},
    /*LPAREN*/ {M_SHIFT, M_SHIFT, M_SHIFT, M_SHIFT, M_SHIFT, M_EQ, M_SHIFT, M_X},
    /*RPAREN*/ {M_REDUCE, M_REDUCE, M_REDUCE, M_REDUCE, M_X, M_REDUCE, M_X, M_REDUCE},
    /*ID    */ {M_REDUCE, M_REDUCE, M_REDUCE, M_REDUCE, M_X, M_REDUCE, M_X, M_REDUCE},
    /*$     */ {M_SHIFT, M_SHIFT, M_SHIFT, M_SHIFT, M_SHIFT, M_X, M_SHIFT, M_X},
};