/**
 * @file adt-stack.c
 * @brief Stack abstruct data type for syntax automata
 * @detail Implementaion of basic stack functions (IAL references)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-09
 */

#include "adt-stack.h"

void Init_stack(ADTStack* s) { s->stackTop = 0; }

void Push_stack(ADTStack* s, SData data) {
    if (!isFull_stack(s)) {
        s->dataArrayStack[s->stackTop] = data;
        s->stackTop++;
    }
}

void Insert_stack(ADTStack* s, SData data, int pos) {
    if (isFull_stack(s) || pos < 0 || pos > s->stackTop) {
        return;
    }

    for (int i = s->stackTop; i > pos; i--) {
        s->dataArrayStack[i] = s->dataArrayStack[i - 1];
    }
    s->dataArrayStack[pos] = data;
    s->stackTop++;
}

void Pop_stack(ADTStack* s) {
    if (!isEmpty_stack(s)) {
        s->stackTop--;
    }
}

int First_token_occur(ADTStack* s) {
    for (int i = s->stackTop - 1; i >= 0; i--) {
        if (s->dataArrayStack[i].symbol == S_TERMINAL) {
            return i;
        }
    }
    return -1;
}

SData First_stack_token(ADTStack* s) { return s->dataArrayStack[First_token_occur(s)]; }

SData getTop_stack(ADTStack* s) { return (s->dataArrayStack[s->stackTop - 1]); }

bool isFull_stack(ADTStack* s) { return (s->stackTop >= STACK_MAX); }

bool isEmpty_stack(ADTStack* s) { return (s->stackTop == 0); }

/* Marker function */
void set_terminal_as_shifted(ADTStack* s) {
    int pos = First_token_occur(s);

    if (pos >= 0 && !isFull_stack(s)) {
        SData shift_marker;
        shift_marker.symbol = S_MARKER;
        shift_marker.type.marker = M_SHIFT;
        Insert_stack(s, shift_marker, pos + 1);
    }
}

/* Stack Elem from token*/
SData token_to_stack(Token token) {

    SData stack_data;
    stack_data.symbol = S_TERMINAL;
    stack_data.type.token = token.type;

    return stack_data;
}

int find_first_marker(ADTStack *s){
    
    for(int i = s->stackTop - 1; i >= 0; i--){
        if( s->dataArrayStack[i].symbol == S_MARKER &&
            s->dataArrayStack[i].type.marker == M_SHIFT){
            return i;
        }
    }

    return -1;
}