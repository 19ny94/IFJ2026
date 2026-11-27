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

typedef enum { SYMBOL_FUNCTION, SYMBOL_VARIABLE } SymbolType;

typedef struct SymbolD {
    SymbolType type; // Decides whether it's function or variable
    union {
        struct {
            bool is_constant;  // Is it val or var
            DataType datatype; // Whether it's an int, float, string, etc.
            int scope_id;      // ID of the scope where this variable lives
        } var;
        struct {
            int param_count;                // How many parameters does it have
            DataType param_list[PARAM_MAX]; // An array of what types parameters have
            DataType return_type;           // What data type does the function return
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
void symtable_init(Symtable* table);

/**
 * @brief Frees all memory associated with the symbol table.
 * @param table Pointer to the Symtable structure to free.
 */
void symtable_free(Symtable* table);

/**
 * @brief Enters a new local scope by pushing a new AVL tree onto the scope stack.
 * @param table Pointer to the Symtable structure.
 */
void symtable_enter_block(Symtable* table); // Pushes a new AVL tree root onto the stack

/**
 * @brief Exits the current local scope by popping and freeing the top AVL tree from the scope
 * stack.
 * @param table Pointer to the Symtable structure.
 */
void symtable_leave_block(Symtable* table); // Pops and frees the top AVL tree

/**
 * @brief Inserts a new symbol into the current scope's AVL tree.
 * @param table Pointer to the Symtable structure
 * @param key Key of the symbol to insert
 * @param data Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 */
bool symtable_insert(Symtable* table, char* key, SymbolData d); // Inserts into the current scope's tree variable

/**
 * @brief Searches for a symbol in the symbol table from top to bottom, handling shadowing.
 * @param table Pointer to the Symtable structure.
 * @param key Key of the symbol to search for.
 */
AVLnode* symtable_search(Symtable* table, char* key);

/**
 * @brief Searches for a symbol in the current scope in the stack.
 * @param table Pointer to the Symtable structure.
 * @param key Key of the symbol to search for.
 */
AVLnode* symtable_search_current_scope(Symtable* table, char* key);

// AVL FUNCTIONS

/**
 * @brief Creates a tree node and sets its values
 * @param key Key of the symbol to insert
 * @param data Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 */
AVLnode* avl_create_node(char* key, SymbolData d);

/**
 * @brief Returns height value, simple support function
 * @param root Tree node we're extracting height from
 */
int avl_height(AVLnode* root);

/**
 * @brief Returns balance of the tree (More children on the left = negative value, right = positive
 * value. Tracks for when it goes over [-1,1], which is when the rotations happen)
 * @param root Tree node we use to count balance from
 */
int avl_balance(AVLnode* root);

/**
 * @brief Searches for a node with a specific key in an AVL tree.
 * @param root Pointer to the root of the AVL tree.
 * @param key Key to search for.
 */
AVLnode* avl_search_tree(AVLnode* root, char* key);

/**
 * @brief Inserts a new node into an AVL tree, maintaining balance.
 * @param root Pointer to the root of the AVL tree.
 * @param key Key of the node to insert
 * @param data Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 * @param success Pointer to a boolean flag indicating success of the insertion. (For example, to
 * deal with duplicate keys)
 */
AVLnode* avl_insert(AVLnode* root, char* key, SymbolData d, bool* success);

/**
 * @brief Deletes a node from an AVL tree, maintaining balance
 * @param root Pointer to the root of the AVL tree.
 * @param key Key of the node to delete.
 */

AVLnode* avl_delete(AVLnode* root, char* key);

/**
 * @brief Finds and returns rightmost node - the maximum
 * @param root Pointer to the root of the AVL tree.
 */
AVLnode* avl_max(AVLnode* root);

/**
 * @brief Performs a right rotation on an AVL tree node to restore balance.
 * @param root Pointer to the root of the subtree to rotate.
 */
AVLnode* avl_rotate_right(AVLnode* root); // Rotation for the AVL

/**
 * @brief Performs a left rotation on an AVL tree node to restore balance.
 * @param root Pointer to the root of the subtree to rotate.
 */
AVLnode* avl_rotate_left(AVLnode* root);

/**
 * @brief Frees all nodes in an AVL tree.
 * @param root pointer to the root of the AVL tree to free.
 */
void avl_free_tree(AVLnode* root); // Destruction of the tree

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
 * @return type of variable, UNKNOWN_TYPE if node is NULL
 */
DataType symtable_get_var_type(AVLnode* node);

/**
 * @brief Returns number of function parameters
 * @param node - AVL node structure
 * @return number of parameters, 0 if node is NULL
 */
int symtable_get_fun_param_num(AVLnode* node);

/**
 * @brief Returns type of function parameter
 * @param node  - AVL node structure
 * @param index - index of parameter
 * @return type of parameter, UNKNOWN_TYPE if node is NULL
 */
DataType symtable_get_param_type(AVLnode* node, int index);

/**
 * @brief Returns return type of function
 * @param node - AVL node structure
 * @return return type of function, UNKNOWN_TYPE if node is NULL
 */
DataType symtable_get_return_type(AVLnode* node);

/**
 * @brief Creates symtable item for variable
 * @param data_type   - type of variable
 * @param is_constant - true if variable can't be modified (val, parameter)
 * @param scope_id - level of the scope it's at
 * @return SymbolData structure of variable
 */
SymbolData symtable_create_symdata_param(DataType data_type, bool is_constant, int scope_id);

/**
 * @brief Creates symtable item for function
 * @param param_count - number of parameters
 * @param data_type   - return type of function
 * @param param_type  - array of parameter types
 * @return SymbolData structure of function
 */
SymbolData symtable_create_symdata_fun(int param_count, DataType data_type, DataType* param_type);

/**
 * @brief Rewrites return type of function (after type inference)
 * @param symtbl   - Symtable structure
 * @param fun_name - name of function
 * @param new_type - derived return type
 * @return ERR_OK       - if success
 *         ERR_INTERNAL - if function wasn't found
 */
ErrorCode symtable_rewrite_fun_type(Symtable* symtbl, char* fun_name, DataType new_type);

/**
 * @brief Helper. Returns scope id
 * @param node - pointer to an avl node
 * @return int - value of scope_id attribute, -1 if something's wrong
 */
int symtable_get_var_scope_id(AVLnode* node);

#endif
