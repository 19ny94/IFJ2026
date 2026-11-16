/**
 * @file adt-stack.c
 * @brief Stack abstruct data type for syntax automata
 * @detail Implementaion of basic stack functions (IAL references)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-09
 */

#include "adt-stack.h"
#include "ast.h"
#include "error.h"
#include "stack-data.h"

void init_stack(ADTStack* s) { s->top = 0; }

void stack_enter(ADTStack* s) {
    /* Create a bottom symbol
     * In precedence SA we need pseudotoken "$" on stack bottom
     * So, if we put "TOKEN_EOF" to fun token_to_precedence_terminal, we exactly
     * get a TERM_DL
     */
    SData bottom;
    bottom.symbol = S_TERMINAL;
    bottom.type.token = TOKEN_EOF;

    push_stack(s, bottom);
}

void push_stack(ADTStack* s, SData data) {
    if (!is_full_stack(s)) {
        s->items[s->top] = data;
        s->top++;
    } else {
        error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
}

void insert_precedence_marker(ADTStack* s, SData data, int pos) {
    if (is_full_stack(s) || pos < 0 || pos > s->top) {
        error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    /* Shift all elemets of stack*/
    for (int i = s->top; i > pos; i--) {
        s->items[i] = s->items[i - 1];
    }
    /* Insert on specific position */
    s->items[pos] = data;
    s->top++;
}

/* Delete(shift) stack top*/
void pop_stack(ADTStack* s) {
    if (!is_empty_stack(s)) {
        s->top--;
    }
}

/* Find first token occurrence index*/
int first_token_occurrence(ADTStack* s) {
    for (int i = s->top - 1; i >= 0; i--) {
        if (s->items[i].symbol == S_TERMINAL) {
            return i;
        }
    }
    return -1;
}

/* Return first token occurrence as stack cell*/
SData first_stack_token(ADTStack* s) { return s->items[first_token_occurrence(s)]; }

/* Return first token occurrence as stack cell*/
SData get_stack_top(ADTStack* s) { return (s->items[s->top - 1]); }

/* Return true if full*/
bool is_full_stack(ADTStack* s) { return (s->top >= STACK_MAX); }

/* Return true if empty*/
bool is_empty_stack(ADTStack* s) { return (s->top == 0); }

/* Marker function */
void set_terminal_as_shifted(ADTStack* s) {
    int pos = first_token_occurrence(s);

    if (pos >= 0 && !is_full_stack(s)) {
        SData shift_marker;
        shift_marker.symbol = S_MARKER;
        shift_marker.type.marker = M_SHIFT;
        insert_precedence_marker(s, shift_marker, pos + 1);
    }
}

/* Stack Elem from token*/
SData token_as_stack_elem(Token token) {

    /* Create stack data structure */
    SData stack_data;

    /* Stack data struture get token attributes*/
    stack_data.symbol = S_TERMINAL;
    stack_data.type.token = token.type;

    return stack_data;
}

/* Find first shift marker */
int find_first_shift(ADTStack* s) {

    for (int i = s->top - 1; i >= 0; i--) {
        if (s->items[i].symbol == S_MARKER && s->items[i].type.marker == M_SHIFT) {
            return i;
        }
    }

    return -1;
}

void push_node(ADTStack* ast_node_stack, ASTNode* node) {
    SData ast_node;
    ast_node.symbol = S_ASTNODE;
    ast_node.type.ast_tree = node;

    push_stack(ast_node_stack, ast_node);
}
