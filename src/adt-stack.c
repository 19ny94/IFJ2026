/**
 * @file adt-stack.c
 * @brief Stack abstruct data type for syntax automata
 * @detail Implementaion of basic stack functions (IAL references)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-09
 */

#include "adt-stack.h"

void Init_stack(ADTStack* s) { s->top = 0; }

void Push_stack(ADTStack* s, SData data) {
    if (!isFull_stack) {
        s->dataArray_stack[s->top] = data;
        s->top++;
    }
}

void Pop_stack(ADTStack* s) {
    if (!isEmpty_stack) {
        s->top--;
    }
}

SData getTop_stack(ADTStack* s) { return (s->dataArray_stack[s->top - 1]); }

bool isFull_stack(ADTStack* s) { return (s->top == STACK_MAX); }

bool isEmpty_stack(ADTStack* s) { return (s->top > 0); }
