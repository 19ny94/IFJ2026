/**
 * @file adt-stack.h
 * @brief Stack abstruct data type for syntax automata
 * @details Implementaion of basic stack functions (IAL references)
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

typedef struct ADTStack {
    SData dataArrayStack[STACK_MAX]; // array for stack
    int stackTop;                    // index of stack's top
} ADTStack;

/** @brief Initialization stack top index
 *  @param ADTStack *s - Stack structure
 */
void Init_stack(ADTStack* s);

/** @brief Analogy of enter instruction from x86 assembly
 *  @details Create a bottom in stack for PSA
 *  @param ADTStack *s - Stack structure
 */
void Stack_enter(ADTStack* s);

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
 *  @return index of first found(from StackTop) token
 */
int First_token_occur(ADTStack* s);

/** @brief Return stack's top data
 *  @param ADTStack *s - Stack structure
 *  @return StackTop data element
 */
SData Get_stack_top(ADTStack* s);

/** @brief Top limit stack control
 *  @param ADTStack *s - Stack structure
 *  @return true  - if stack is full
 *          false - if not
 */
bool isFull_stack(ADTStack* s);

/** @brief Bottom limit stack control
 *  @param ADTStack *s - Stack structure
 *  @return true  - if stack is empty
 *          false - if not
 */
bool isEmpty_stack(ADTStack* s);

/** @brief Change terminal parametr, tells that terminal was shifted
 *  @param ADTStack *s - Stack structure
 */
void Set_terminal_as_shifted(ADTStack* s);

/** @brief Find first token in stack
 *  @param ADTStack *s - Stack structure
 *  @return first StackData element with token
 */
SData First_stack_token(ADTStack* s);

/** @brief Make stack element from token
 *  @param ADTStack *s - Stack structure
 *  @param Token token - scanner given token
 *  @return StackData element from given token
 */
SData Token_as_stack_elem(Token token);

/** @brief Insert(not really push) marker to a specific position
 *  @details In PSA, sometimes there is a need to place a marker after the first terminal.
 *  @param ADTStack *s - Stack structure
 *  @param SData data -  The data type stored in each stack cell
 *  @param pos - specific position to insert
 */
void Insert_precedence_marker(ADTStack* s, SData data, int pos);

/** @brief Function find index of first(from StackTop) shift marker
 *  @param ADTStack *s - Stack structure
 *  @return index of shift marker
 */
int Find_first_shift(ADTStack* s);

/** @brief Push ASt node as a stack element
 *  @param ADTStack *ast_node_stack - Stack structure, which contain AST nodes
 *  @param ASTnode* node - AST node, which we want to push on stack
 */
void push_node(ADTStack* ast_node_stack, struct astnode* node);

#endif
