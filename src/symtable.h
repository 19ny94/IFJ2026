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
/** Maximum number of function parameters */
#define PARAM_MAX 2000
#include "ast.h" // for the datatype

/** @brief Kind of symbol stored in symtable */
typedef enum {
    SYMBOL_FUNCTION, ///< function (stored in global tree)
    SYMBOL_VARIABLE  ///< variable or parameter (stored in scope stack)
} SymbolType;

/** @brief Data of one symbol (function or variable) */
typedef struct SymbolD {
    SymbolType type; ///< decides whether it's function or variable
    /** @brief Symbol information, depends on type */
    union {
        /** @brief Variable information */
        struct {
            bool is_constant;  ///< val (true) or var (false)
            DataType datatype; ///< type of variable: Int, Double, String, etc.
            int scope_id;      ///< id of the scope where this variable lives
        } var;                 ///< used when type is SYMBOL_VARIABLE
        /** @brief Function information */
        struct {
            int param_count;                ///< number of parameters
            DataType param_list[PARAM_MAX]; ///< types of parameters
            DataType return_type;           ///< return type of function
        } func;                             ///< used when type is SYMBOL_FUNCTION
    } info;                                 ///< variable or function information
} SymbolData;

/** @brief Node of AVL tree */
typedef struct avlnode {
    char* key;             ///< name of function/variable, used as the key
    SymbolData data;       ///< data of the symbol
    struct avlnode* left;  ///< left subtree (smaller keys)
    struct avlnode* right; ///< right subtree (bigger keys)
    int height;            ///< height of the subtree with this node as root
} AVLnode;

/**
 * @brief Symbol table
 * @details Handles scopes and shadowing through a scope stack.
 *          Every scope is a separate AVL tree with variables,
 *          functions are stored in one global AVL tree.
 */
typedef struct {
    ADTStack scope_stack; ///< stack of local scopes (AVL trees of variables)
    AVLnode* global_tree; ///< AVL tree of functions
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
 * @brief Inserts a new symbol into the symbol table.
 * @details Functions are inserted into the global tree,
 *          variables into the AVL tree of the current scope.
 * @param table Pointer to the Symtable structure
 * @param key Key of the symbol to insert
 * @param d Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 * @return true if success, false if the key already exists, memory allocation failed
 *         or variable is declared outside any scope
 */
bool symtable_insert(Symtable* table, char* key, SymbolData d); // Inserts into the current scope's tree variable

/**
 * @brief Searches for a symbol in the symbol table from top to bottom, handling shadowing.
 * @param table Pointer to the Symtable structure.
 * @param key Key of the symbol to search for.
 * @return found node, NULL if the symbol wasn't found
 */
AVLnode* symtable_search(Symtable* table, char* key);

/**
 * @brief Searches for a symbol in the current scope in the stack.
 * @param table Pointer to the Symtable structure.
 * @param key Key of the symbol to search for.
 * @return found node, NULL if the symbol wasn't found in the current scope
 */
AVLnode* symtable_search_current_scope(Symtable* table, char* key);

// AVL FUNCTIONS

/**
 * @brief Creates a tree node and sets its values
 * @details Key is copied, height of the new node is 1.
 * @param key Key of the symbol to insert
 * @param d Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 * @return new node, NULL if memory allocation failed
 */
AVLnode* avl_create_node(char* key, SymbolData d);

/**
 * @brief Returns height value, simple support function
 * @param root Tree node we're extracting height from
 * @return height of the node, 0 if root is NULL
 */
int avl_height(AVLnode* root);

/**
 * @brief Returns balance of the tree (More children on the left = negative value, right = positive
 * value. Tracks for when it goes over [-1,1], which is when the rotations happen)
 * @param root Tree node we use to count balance from
 * @return height of right subtree minus height of left subtree, 0 if root is NULL
 */
int avl_balance(AVLnode* root);

/**
 * @brief Searches for a node with a specific key in an AVL tree.
 * @param root Pointer to the root of the AVL tree.
 * @param key Key to search for.
 * @return found node, NULL if the key isn't in the tree
 */
AVLnode* avl_search_tree(AVLnode* root, char* key);

/**
 * @brief Inserts a new node into an AVL tree, maintaining balance.
 * @param root Pointer to the root of the AVL tree.
 * @param key Key of the node to insert
 * @param d Data the node has inside. Is it a variable or function, is it a constant or not
 * (variable), and everything else
 * @param success Pointer to a boolean flag indicating success of the insertion. (For example, to
 * deal with duplicate keys). Must be set to true before the call.
 * @return new root of the tree (it can change after rotations)
 */
AVLnode* avl_insert(AVLnode* root, char* key, SymbolData d, bool* success);

/**
 * @brief Deletes a node from an AVL tree, maintaining balance
 * @param root Pointer to the root of the AVL tree.
 * @param key Key of the node to delete.
 * @return new root of the tree (it can change after rotations)
 */
AVLnode* avl_delete(AVLnode* root, char* key);

/**
 * @brief Finds and returns rightmost node - the maximum
 * @param root Pointer to the root of the AVL tree.
 * @return node with the biggest key, NULL if the tree is empty
 */
AVLnode* avl_max(AVLnode* root);

/**
 * @brief Performs a right rotation on an AVL tree node to restore balance.
 * @param y Pointer to the root of the subtree to rotate.
 * @return new root of the subtree (former left child of y)
 */
AVLnode* avl_rotate_right(AVLnode* y);

/**
 * @brief Performs a left rotation on an AVL tree node to restore balance.
 * @param y Pointer to the root of the subtree to rotate.
 * @return new root of the subtree (former right child of y)
 */
AVLnode* avl_rotate_left(AVLnode* y);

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
 *         false - otherwise
 */
bool symtable_is_function(AVLnode* node);

/**
 * @brief Indicates whether symbol is variable
 * @param node - AVL node structure
 * @return true  - if symbol is variable
 *         false - otherwise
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
 * @param scope_id    - id of the scope where the variable is declared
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
 * @brief Returns scope id of variable
 * @param node - pointer to an AVL node
 * @return value of scope_id attribute, -1 if node is NULL or isn't a variable
 */
int symtable_get_var_scope_id(AVLnode* node);

#endif
