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
    if (!isFull_stack) {
        s->dataArrayStack[s->stackTop] = data;
        s->stackTop++;
    }
}

void Pop_stack(ADTStack* s) {
    if (!isEmpty_stack) {
        s->stackTop--;
    }
}

int First_token_occur(ADTStack* s) {
    for (int i = s->stackTop; i >= 0; i--) {
        if (s->dataArrayStack[i].symbol == S_TERMINAL) {
            return i;
        }
    }
    return -1;
}

SData getTop_stack(ADTStack* s) { return (s->dataArrayStack[s->stackTop - 1]); }

bool isFull_stack(ADTStack* s) { return (s->stackTop == STACK_MAX); }

bool isEmpty_stack(ADTStack* s) { return (s->stackTop > 0); }
