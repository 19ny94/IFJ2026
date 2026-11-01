/**
 * @file symtable.c
 * @brief AVL tree data structure
 * @detail Implementations of AVL tree functions in context of symtable
 *
 * @author Sydorenko Yehor <xsydory00@stud.fit.vut.cz>
 * @date 2026-10-17
 */

#include "symtable.h"
#include <stdlib.h>

//
void Symtable_Init(Symtable* table) {
    if (table == NULL)
        return;

    Init_stack(&table->scope_stack);
}

// We are entering a new, local scope
void Symtable_EnterBlock(Symtable* table) {
    if (table == NULL)
        return;

    SData new_scope_data;
    new_scope_data.symbol = S_SCOPE;
    new_scope_data.type.scope_root = NULL;

    Push_stack(&(table->scope_stack), new_scope_data);
}

// We are exiting the local scope
void Symtable_LeaveBlock(Symtable* table) {
    if (table == NULL)
        return;
    // 1. Get the AVL tree root of the current scope from the top of the stack
    SData top_data = getTop_stack(&(table->scope_stack));

    // Free all nodes in this scope's AVL tree to prevent memory leaks
    FreeTree(top_data.type.scope_root);

    Pop_stack(&(table->scope_stack));
}