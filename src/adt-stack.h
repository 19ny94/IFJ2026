/**
 * @file adt-stack.h
 * @brief Stack abstruct data type for syntax automata
 * @detail Implementaion of basic stack functions (IAL references)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-09
 */

#define STACK_MAX 100 // Stack max elements counter

typedef struct s_stack {
    SData dataArray_stack[STACK_MAX] // array for stack
        int top;                     // index of stack's top
};

/* @brief Initialization stack top index */
void Init_stack(stack* s);
/* @brief Put data on stack's top */
void Push_stack(stack* s, SData data);
/* @brief Move stack's top index */
void Pop_stack(stack* s);
/* @brief Return stack's top data */
SData getTop_stack(stack* s);
/* @brief Top limit stack control */
bool isFull_stack(stack* s);
/* @brief Bottom limit stack control*/
bool isEmpty_stack(stack* s);
