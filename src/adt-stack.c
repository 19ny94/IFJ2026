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

void Init_stack(ADTStack* s) { s->stackTop = 0; }

void Stack_enter(ADTStack* s) {
    /* Create a bottom symbol
     * In precedence SA we need pseudotoken "$" on stack bottom
     * So, if we put "TOKEN_EOF" to fun token_to_precedence_terminal, we exactly
     * get a TERM_DL
     */
    SData bottom;
    bottom.symbol = S_TERMINAL;
    bottom.type.token = TOKEN_EOF;

    Push_stack(s, bottom);
}

void Push_stack(ADTStack* s, SData data) {
    if (!isFull_stack(s)) {
        s->dataArrayStack[s->stackTop] = data;
        s->stackTop++;
    } else {
        error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
}

void Insert_precedence_marker(ADTStack* s, SData data, int pos) {
    if (isFull_stack(s) || pos < 0 || pos > s->stackTop) {
        error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    /* Shift all elemets of stack*/
    for (int i = s->stackTop; i > pos; i--) {
        s->dataArrayStack[i] = s->dataArrayStack[i - 1];
    }
    /* Insert on specific position */
    s->dataArrayStack[pos] = data;
    s->stackTop++;
}

/* Delete(shift) stack top*/
void Pop_stack(ADTStack* s) {
    if (!isEmpty_stack(s)) {
        s->stackTop--;
    }
}

/* Find first token occurrence index*/
int First_token_occur(ADTStack* s) {
    for (int i = s->stackTop - 1; i >= 0; i--) {
        if (s->dataArrayStack[i].symbol == S_TERMINAL) {
            return i;
        }
    }
    return -1;
}

/* Return first token occurrence as stack cell*/
SData First_stack_token(ADTStack* s) { return s->dataArrayStack[First_token_occur(s)]; }

/* Return first token occurrence as stack cell*/
SData Get_stack_top(ADTStack* s) { return (s->dataArrayStack[s->stackTop - 1]); }

/* Return true if full*/
bool isFull_stack(ADTStack* s) { return (s->stackTop >= STACK_MAX); }

/* Return true if empty*/
bool isEmpty_stack(ADTStack* s) { return (s->stackTop == 0); }

/* Marker function */
void Set_terminal_as_shifted(ADTStack* s) {
    int pos = First_token_occur(s);

    if (pos >= 0 && !isFull_stack(s)) {
        SData shift_marker;
        shift_marker.symbol = S_MARKER;
        shift_marker.type.marker = M_SHIFT;
        Insert_precedence_marker(s, shift_marker, pos + 1);
    }
}

/* Stack Elem from token*/
SData Token_as_stack_elem(Token token) {

    /* Create stack data structure */
    SData stack_data;

    /* Stack data struture get token attributes*/
    stack_data.symbol = S_TERMINAL;
    stack_data.type.token = token.type;

    return stack_data;
}

/* Find first shift marker */
int Find_first_shift(ADTStack* s) {

    for (int i = s->stackTop - 1; i >= 0; i--) {
        if (s->dataArrayStack[i].symbol == S_MARKER && s->dataArrayStack[i].type.marker == M_SHIFT) {
            return i;
        }
    }

    return -1;
}

void push_node(ADTStack* ast_node_stack, ASTNode* node) {
    SData ast_node;
    ast_node.symbol = S_ASTNODE;
    ast_node.type.ast_tree = node;

    Push_stack(ast_node_stack, ast_node);
}
