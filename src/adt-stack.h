/**
 * @file adt-stack.h
 * @brief Stack abstruct data type for syntax automata
 * @detail Implementaion of basic stack functions (IAL references)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-09
 */

#ifndef ADT_STACK_H
#define ADT_STACK_H

#define STACK_MAX 100 // Stack max elements counter
#include "stack-data.h"
#include <stdbool.h>

typedef struct {
    SData dataArrayStack[STACK_MAX]; // array for stack
    int stackTop;                    // index of stack's top
} ADTStack;

/** @brief Initialization stack top index */
void Init_stack(ADTStack* s);
/** @brief Put data on stack's top */
void Push_stack(ADTStack* s, SData data);
/** @brief Move stack's top index */
void Pop_stack(ADTStack* s);
/** @brief Return first terminal occurence*/
int First_token_occur(ADTStack* s);
/** @brief Return stack's top data */
SData getTop_stack(ADTStack* s);
/** @brief Top limit stack control */
bool isFull_stack(ADTStack* s);
/** @brief Bottom limit stack control*/
bool isEmpty_stack(ADTStack* s);
/** @brief Change terminal parametr, tells that terminal was shifted*/
void set_terminal_as_shifted(ADTStack *s);
/** @brief Find first token in stack*/
SData First_stack_token(ADTStack *s);
/** @brief Make token as a stack element*/
SData token_to_stack(Token token);

void Insert_stack(ADTStack* s, SData data, int pos);

#endif