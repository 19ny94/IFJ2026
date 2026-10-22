/**
 * @file bottom-up-parse.c
 * @brief Functions to provide bottom-up parsing, conversion token to terminal
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-15
 */
#include "bottom-up-parse.h"
#include "adt-stack.h"
#include "scanner.h"
#include "stack-data.h"

#define NUMB_OF_TERM 8

/**
 * @brief Symbols used in the right-hand sides of precedence grammar rules.
 */
typedef enum {
    PSA_EXP,         // E
    PSA_ADD,         //+
    PSA_UNARY_PLUS,  // Unary_minus
    PSA_UNARY_MINUS, // Unary_plus
    PSA_ID           // i
} Precedence_grammar;

/**
 * @brief Right-hand side of one precedence grammar rule.
 */
typedef struct {
    Precedence_grammar gram_arr[3];
    int len;
} precedence_rule;

/**
 * @brief Right-hand sides of grammar rules that reduce to E.
 * Each entry represents a production of the form E -> RHS.
 */
static const precedence_rule precedence_rule_table[] = {
    {{PSA_EXP}, 1},                  // E := E
    {{PSA_EXP, PSA_ADD, PSA_EXP}, 3} // E := E + E
    /* TODO: finish*/
};

bool stack_expects_unary(ADTStack* s) {
    /* If stack is empty - that start of expression and we expected unary minus*/
    if (isEmpty_stack(s)) {
        return true;
    }

    /* Let's see what stack hide*/
    SData top = getTop_stack(s);

    /* If top is non-terminal - we expect binary operator */
    if (top.symbol == S_NONTERMINAL) {
        return false;
    }

    /** After marker also expect unary - we
     * reduce generally in case of second argument of binary operators
     * I assume that expression as a "a + -b" */
    if (top.symbol == S_MARKER) {
        return true;
    }

    /* The same as with non-terminals - we expect binary operators after identificators*/
    switch (top.type.token) {
    case TOKEN_ID:
    case TOKEN_INT:
    case TOKEN_FLOAT:
    case TOKEN_RPAREN:
        return false;

    /* For all other cases i assume that unary can be */
    default:
        return true;
    }
}

/** Just for get shirft or reduce there no need
    to implement table for 16 operatio*/
Terminal token_to_precedence_terminal(TokenTypes token) {
    switch (token) {
    case TOKEN_ID:
    case TOKEN_INT:
    case TOKEN_FLOAT:
        return TERM_ID;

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

void botton_up_analyse(ADTStack* s, Token token) {

    Token current = token;

    if (current.type == TOKEN_SUB && stack_expects_unary(s)) {
        current.type = TOKEN_UNARY_MINUS;
    }

    Terminal input_terminal = token_to_precedence_terminal(current.type);

    PreTbMarkers marker = precedence_table[token_to_precedence_terminal(First_stack_token(s).type.token)]
                                          [input_terminal];

    switch (marker) {
    case (M_SHIFT):
        marker_shift(s, current);
    case (M_EQ):
        marker_equal(s, current);
    case (M_REDUCE): /*TODO*/;
    case (M_X): /*TODO ERROR*/;
    }
}

/* Change last terminal, for example, a on a<
    Push next symbol*/
void marker_shift(ADTStack* s, Token token) {

    /* Insert shift marker after first terminal*/
    SData shift_marker;
    shift_marker.symbol = S_MARKER;
    shift_marker.type.marker = M_SHIFT;
    Insert_stack(s, shift_marker, First_token_occur(s) + 1);

    /* Push new token on stack*/
    Push_stack(s, token_to_stack(token));
}

void marker_equal(ADTStack* s, Token token) {
    /* Just push new token on a stack*/
    Push_stack(s, token_to_stack(token));
}

/*TODO*/
void marker_reduce(ADTStack* s) { SData token = First_stack_token(s); }