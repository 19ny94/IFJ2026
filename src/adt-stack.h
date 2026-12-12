/**
 * @file adt-stack.h
 * @brief Stack abstruct data type
 * @details Implementaion of basic stack functions (IAL references)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-09
 */

#ifndef ADT_STACK_H
#define ADT_STACK_H

/** Define max stack elements counter
    because in general, stack - pseudodynamic structure*/
#define STACK_MAX 100
#include "stack-data.h"
#include <stdbool.h>

/** @brief Stack data type structure
 */
typedef struct ADTStack {
    /** array for stack */
    SData items[STACK_MAX];
    /** index of stack's top */
    int top;
} ADTStack;

/** @brief Initialization stack top index
 *  @param s - Stack structure
 */
void init_stack(ADTStack* s);

/** @brief Analogy of enter instruction from x86 assembly
 *  @details Create a bottom in stack for PSA
 *  @param s - Stack structure
 */
void stack_enter(ADTStack* s);

/** @brief Put data on stack's top
 *  @param s - Stack structure
 *  @param data -  The data type stored in each stack cell
 */
void push_stack(ADTStack* s, SData data);

/** @brief Move stack's top index
 *  @param s - Stack structure
 */
void pop_stack(ADTStack* s);

/** @brief Return first terminal occurence
 *  @param s - Stack structure
 *  @return index of first found(from StackTop) token
 *          -1 - if there no tokens(alias terminals)
 */
int first_token_occurence(ADTStack* s);

/** @brief Return stack's top data
 *  @param s - Stack structure
 *  @return StackTop data element
 */
SData get_stack_top(ADTStack* s);

/** @brief Top limit stack control
 *  @param s - Stack structure
 *  @return true  - if stack is full
 *          false - if not
 */
bool is_full_stack(ADTStack* s);

/** @brief Bottom limit stack control
 *  @param s - Stack structure
 *  @return true  - if stack is empty
 *          false - if not
 */
bool is_empty_stack(ADTStack* s);

/** @brief Put M_SHIFT marker after first terminal symbol
 *  @param s - Stack structure
 */
void set_terminal_as_shifted(ADTStack* s);

/** @brief Find first token in stack
 *  @param s - Stack structure
 *  @return first StackData element with token
 */
SData first_stack_token(ADTStack* s);

/** @brief Make stack element from token
 *  @param token - scanner given token
 *  @return StackData element from given token
 */
SData token_as_stack_elem(Token token);

/** @brief Insert(not really push) marker to a specific position
 *  @details In PSA, sometimes there is a need to place a marker after the first terminal.
 *  @param s - Stack structure
 *  @param data -  The data type stored in each stack cell
 *  @param pos - specific position to insert
 */
void insert_precedence_marker(ADTStack* s, SData data, int pos);

/** @brief Function find index of first(from StackTop) shift marker
 *  @param s - Stack structure
 *  @return index of shift marker
 *          -1 - if there no M_SHIFT marker
 */
int find_first_shift(ADTStack* s);

/** @brief Push AST node as a stack element
 *  @param ast_node_stack - Stack structure, which contain AST nodes
 *  @param node - AST node, which we want to push on stack
 */
void push_node(ADTStack* ast_node_stack, struct astnode* node);

#endif
