/**
 * @file symtable.h
 * @brief AVL tree data structure
 * @details Declaration of data types and functions needed for an AVL tree
 *
 * @author Sydorenko Yehor <xsydory00@stud.fit.vut.cz>
 * @date 2026-10-17
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "adt-stack.h" // for Scope Stack
#include <stdbool.h>
#define PARAM_MAX 2000
#include "ast.h" // for the datatype

typedef enum { Function_T, Variable_T } what_type_t;

typedef struct SymbolD {
    what_type_t type; // Decides whether it's function or variable
    union {
        struct {
            bool is_constant; // Is it val or var
            data_t datatype;  // Whether it's an int, float, string, etc.
        } var;
        struct {
            int param_count;              // How many parameters does it have
            data_t param_list[PARAM_MAX]; // An array of what types parameters have
            data_t return_type;           // What data type does the function return
        } func;
    } info;
} SymbolData;

typedef struct avlnode {
    char* key; // The name of function/variable. This will be the key
    SymbolData data;
    struct avlnode* left;
    struct avlnode* right;
    int height;
} AVLnode;

// Handling Scopes and Shadowing through a Scope Stack
typedef struct {
    ADTStack scope_stack;
    AVLnode* global_tree;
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
 * @param table Pointer to the Symtable structure
 * @param key Key of the symbol to insert
 * @param data Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 */
bool Symtable_Insert(Symtable* table, char* key,
                     SymbolData d); // Inserts into the current scope's tree variable

/**
 * @brief Searches for a symbol in the symbol table from top to bottom, handling shadowing.
 * @param table Pointer to the Symtable structure.
 * @param key Key of the symbol to search for.
 */
AVLnode* Symtable_Search(Symtable* table, char* key);

/**
 * @brief Searches for a symbol in the current scope in the stack.
 * @param table Pointer to the Symtable structure.
 * @param key Key of the symbol to search for.
 */
AVLnode* Symtable_Search_CurrentScope(Symtable* table, char* key);

// AVL FUNCTIONS

/**
 * @brief Creates a tree node and sets its values
 * @param key Key of the symbol to insert
 * @param data Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 */
AVLnode* AVL_CreateNode(char* key, SymbolData d);

/**
 * @brief Returns height value, simple support function
 * @param root Tree node we're extracting height from
 */
int AVL_Height(AVLnode* root);

/**
 * @brief Returns balance of the tree (More children on the left = negative value, right = positive
 * value. Tracks for when it goes over [-1,1], which is when the rotations happen)
 * @param root Tree node we use to count balance from
 */
int AVL_Balance(AVLnode* root);

/**
 * @brief Searches for a node with a specific key in an AVL tree.
 * @param root Pointer to the root of the AVL tree.
 * @param key Key to search for.
 */
AVLnode* AVL_SearchTree(AVLnode* root, char* key);

/**
 * @brief Inserts a new node into an AVL tree, maintaining balance.
 * @param root Pointer to the root of the AVL tree.
 * @param key Key of the node to insert
 * @param data Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 * @param success Pointer to a boolean flag indicating success of the insertion. (For example, to
 * deal with duplicate keys)
 */
AVLnode* AVL_Insert(AVLnode* root, char* key, SymbolData d, bool* success);

/**
 * @brief Deletes a node from an AVL tree, maintaining balance
 * @param root Pointer to the root of the AVL tree.
 * @param key Key of the node to delete.
 */

AVLnode* AVL_Delete(AVLnode* root, char* key);

/**
 * @brief Finds and returns rightmost node - the maximum
 * @param root Pointer to the root of the AVL tree.
 */
AVLnode* AVL_Max(AVLnode* root);

/**
 * @brief Performs a right rotation on an AVL tree node to restore balance.
 * @param root Pointer to the root of the subtree to rotate.
 */
AVLnode* AVL_RotateRight(AVLnode* root); // Rotation for the AVL

/**
 * @brief Performs a left rotation on an AVL tree node to restore balance.
 * @param root Pointer to the root of the subtree to rotate.
 */
AVLnode* AVL_RotateLeft(AVLnode* root);

/**
 * @brief Frees all nodes in an AVL tree.
 * @param root pointer to the root of the AVL tree to free.
 */
void AVL_FreeTree(AVLnode* root); // Destruction of the tree

/**
 * @brief Returns bigger number of the two
 * @param a first number
 * @param b second number
 */
int max(int a, int b);

/**
 * @brief Indicates whether variable is constant
 * @param node - AVL node structure
 * @return true  - if variable is constant
 *         false - if variable isn't constant or node is NULL
 */
bool symtable_is_constant(AVLnode* node);

/**
 * @brief Indicates whether symbol is function
 * @param node - AVL node structure
 * @return true  - if symbol is function
 *         false - else
 */
bool symtable_is_function(AVLnode* node);

/**
 * @brief Indicates whether symbol is variable
 * @param node - AVL node structure
 * @return true  - if symbol is variable
 *         false - else
 */
bool symtable_is_variable(AVLnode* node);

/**
 * @brief Returns type of variable
 * @param node - AVL node structure
 * @return type of variable, UNKNOWN_t if node is NULL
 */
data_t symtable_return_var_type(AVLnode* node);

/**
 * @brief Returns number of function parameters
 * @param node - AVL node structure
 * @return number of parameters, 0 if node is NULL
 */
int symtable_return_fun_param_num(AVLnode* node);

/**
 * @brief Returns type of function parameter
 * @param node  - AVL node structure
 * @param index - index of parameter
 * @return type of parameter, UNKNOWN_t if node is NULL
 */
data_t symtable_return_param_type(AVLnode* node, int index);

/**
 * @brief Returns return type of function
 * @param node - AVL node structure
 * @return return type of function, UNKNOWN_t if node is NULL
 */
data_t symtable_fun_return_type(AVLnode* node);

/**
 * @brief Creates symtable item for variable
 * @param data_type   - type of variable
 * @param is_constant - true if variable can't be modified (val, parameter)
 * @return SymbolData structure of variable
 */
SymbolData symtable_create_symdata_param(data_t data_type, bool is_constant);

/**
 * @brief Creates symtable item for function
 * @param param_count - number of parameters
 * @param data_type   - return type of function
 * @param param_type  - array of parameter types
 * @return SymbolData structure of function
 */
SymbolData create_symdata_fun(int param_count, data_t data_type, data_t* param_type);

/**
 * @brief Rewrites return type of function (after type inference)
 * @param symtbl   - Symtable structure
 * @param fun_name - name of function
 * @param new_type - derived return type
 * @return ERR_OK       - if success
 *         ERR_INTERNAL - if function wasn't found
 */
ErrorCode rewrite_fun_type(Symtable* symtbl, char* fun_name, data_t new_type);

#endif
