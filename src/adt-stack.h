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
    SData items[STACK_MAX]; // array for stack
    int top;                // index of stack's top
} ADTStack;

/** @brief Initialization stack top index
 *  @param ADTStack *s - Stack structure
 */
void init_stack(ADTStack* s);

/** @brief Analogy of enter instruction from x86 assembly
 *  @details Create a bottom in stack for PSA
 *  @param ADTStack *s - Stack structure
 */
void stack_enter(ADTStack* s);

/** @brief Put data on stack's top
 *  @param ADTStack *s - Stack structure
 *  @param SData data -  The data type stored in each stack cell
 */
void push_stack(ADTStack* s, SData data);

/** @brief Move stack's top index
 *  @param ADTStack *s - Stack structure
 */
void pop_stack(ADTStack* s);

/** @brief Return first terminal occurence
 *  @param ADTStack *s - Stack structure
 *  @return index of first found(from StackTop) token
 */
int first_token_occurrence(ADTStack* s);

/** @brief Return stack's top data
 *  @param ADTStack *s - Stack structure
 *  @return StackTop data element
 */
SData get_stack_top(ADTStack* s);

/** @brief Top limit stack control
 *  @param ADTStack *s - Stack structure
 *  @return true  - if stack is full
 *          false - if not
 */
bool is_full_stack(ADTStack* s);

/** @brief Bottom limit stack control
 *  @param ADTStack *s - Stack structure
 *  @return true  - if stack is empty
 *          false - if not
 */
bool is_empty_stack(ADTStack* s);

/** @brief Change terminal parametr, tells that terminal was shifted
 *  @param ADTStack *s - Stack structure
 */
void set_terminal_as_shifted(ADTStack* s);

/** @brief Find first token in stack
 *  @param ADTStack *s - Stack structure
 *  @return first StackData element with token
 */
SData first_stack_token(ADTStack* s);

/** @brief Make stack element from token
 *  @param ADTStack *s - Stack structure
 *  @param Token token - scanner given token
 *  @return StackData element from given token
 */
SData token_as_stack_elem(Token token);

/** @brief Insert(not really push) marker to a specific position
 *  @details In PSA, sometimes there is a need to place a marker after the first terminal.
 *  @param ADTStack *s - Stack structure
 *  @param SData data -  The data type stored in each stack cell
 *  @param pos - specific position to insert
 */
void insert_precedence_marker(ADTStack* s, SData data, int pos);

/** @brief Function find index of first(from StackTop) shift marker
 *  @param ADTStack *s - Stack structure
 *  @return index of shift marker
 */
int find_first_shift(ADTStack* s);

/** @brief Push ASt node as a stack element
 *  @param ADTStack *ast_node_stack - Stack structure, which contain AST nodes
 *  @param ASTnode* node - AST node, which we want to push on stack
 */
void push_node(ADTStack* ast_node_stack, struct astnode* node);

#endif
