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

/** Define max stack elements counter
 *  cause in general, stack - pseudodynamic structure*/
#define STACK_MAX 100
#include "stack-data.h"
#include <stdbool.h>

typedef struct {
    SData dataArrayStack[STACK_MAX]; // array for stack
    int stackTop;                    // index of stack's top
} ADTStack;

/** @brief Initialization stack top index
 *  @param ADTStack *s - Stack structure
 */
void Init_stack(ADTStack* s);

/** @brief Put data on stack's top
 *  @param ADTStack *s - Stack structure
 *  @param SData data -  The data type stored in each stack cell
 */
void Push_stack(ADTStack* s, SData data);

/** @brief Move stack's top index
 *  @param ADTStack *s - Stack structure
 */
void Pop_stack(ADTStack* s);

/** @brief Return first terminal occurence
 *  @param ADTStack *s - Stack structure
 */
int First_token_occur(ADTStack* s);

/** @brief Return stack's top data
 *  @param ADTStack *s - Stack structure
 */
SData getTop_stack(ADTStack* s);

/** @brief Top limit stack control
 *  @param ADTStack *s - Stack structure
 */
bool isFull_stack(ADTStack* s);

/** @brief Bottom limit stack control
 *  @param ADTStack *s - Stack structure
 */
bool isEmpty_stack(ADTStack* s);

/** @brief Change terminal parametr, tells that terminal was shifted
 *  @param ADTStack *s - Stack structure
 */
void set_terminal_as_shifted(ADTStack* s);

/** @brief Find first token in stack
 *  @param ADTStack *s - Stack structure
 */
SData First_stack_token(ADTStack* s);

/** @brief Make token as a stack element
 *  @param ADTStack *s - Stack structure
 */
SData token_to_stack(Token token);

/** @brief
 *  @param ADTStack *s - Stack structure
 */
void Insert_stack(ADTStack* s, SData data, int pos);


int find_first_marker(ADTStack *s);

#endif