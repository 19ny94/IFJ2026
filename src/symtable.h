/**
 * @file symtable.h
 * @brief AVL tree data structure
 * @detail Declaration of data types and functions needed for an AVL tree
 *
 * @author Sydorenko Yehor <xsydory00@stud.fit.vut.cz>
 * @date 2026-10-17
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "adt-stack.h" // for Scope Stack
#include <stdbool.h>

typedef enum { Function_T, Variable_T } what_type_t;

typedef struct avlnode {
    char* name; // key for the tree

    what_type_t type; // decides whether it's function or variable
    union {
        struct {
            bool is_constant; // is it val or var
            // TODO: implement data types
        } var;
        struct {
            int param_count;
            // TODO: implement parameter types
        } func;
    } data;
    struct avlnode* left;
    struct avlnode* right;
    int height;
} AVLnode;

// Handling Scopes and Shadowing through a Scope Stack
typedef struct {
    ADTStack scope_stack;
} Symtable;

// SYMTABLE FUNCTIONS

/**
 * @brief Initializes the symbol table.
 * @param table Pointer to the Symtable structure to initialize.
 */
void Symtable_Init(Symtable* table);

/**
 * @brief Frees all memory associated with the symbol table.
 * @param table Pointer to the Symtable structure to free.
 */
void Symtable_Free(Symtable* table);

/**
 * @brief Enters a new local scope by pushing a new AVL tree onto the scope stack.
 * @param table Pointer to the Symtable structure.
 */
void Symtable_EnterBlock(Symtable* table); // Pushes a new AVL tree root onto the stack

/**
 * @brief Exits the current local scope by popping and freeing the top AVL tree from the scope
 * stack.
 * @param table Pointer to the Symtable structure.
 */
void Symtable_LeaveBlock(Symtable* table); // Pops and frees the top AVL tree

/**
 * @brief Inserts a new symbol into the current scope's AVL tree.
 * @param table Pointer to the Symtable structure.
 * @param name Name/key of the symbol to insert.
 * @param type Type of the symbol (function or variable).
 */
bool Symtable_Insert(Symtable* table, char* name,
                     what_type_t type); // Inserts into the current scope's tree

/**
 * @brief Searches for a symbol in the symbol table from top to bottom, handling shadowing.
 * @param table Pointer to the Symtable structure.
 * @param key Name/key of the symbol to search for.
 */
AVLnode* Symtable_Lookup(Symtable* table,
                         char* key); // Searches stack from top to bottom (shadowing)

// AVL FUNCTIONS

/**
 * @brief Searches for a node with a specific key in an AVL tree.
 * @param root Pointer to the root of the AVL tree.
 * @param key Key to search for.
 */
AVLnode* SearchTree(AVLnode* root, char* key);

/**
 * @brief Inserts a new node into an AVL tree, maintaining balance.
 * @param root Pointer to the root of the AVL tree.
 * @param name Name/key of the node to insert.
 * @param type Type of the node.
 * @param success Pointer to a boolean flag indicating success of the insertion. (For example, to
 * deal with duplicate keys)
 */
AVLnode* AVL_Insert(AVLnode* root, char* name, what_type_t type, bool* success);

/**
 * @brief Performs a right rotation on an AVL tree node to restore balance.
 * @param root Pointer to the root of the subtree to rotate.
 */
AVLnode* RotateRight(AVLnode* root); // Rotation for the AVL

/**
 * @brief Performs a left rotation on an AVL tree node to restore balance.
 * @param root Pointer to the root of the subtree to rotate.
 */
AVLnode* RotateLeft(AVLnode* root);

/**
 * @brief Frees all nodes in an AVL tree.
 * @param root pointer to the root of the AVL tree to free.
 */
void FreeTree(AVLnode* root); // Destruction of the tree

#endif
