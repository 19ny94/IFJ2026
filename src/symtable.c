/**
 * @file symtable.c
 * @brief AVL tree data structure
 * @details Implementation of AVL tree functions in context of symtable
 *
 * @author Sydorenko Yehor <xsydory00@stud.fit.vut.cz>
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-17
 */

#include "symtable.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

/**
 * @brief Returns the bigger of two numbers
 * @param a first number
 * @param b second number
 * @return the bigger of a and b
 */
int max(int a, int b) { return (a > b) ? a : b; }

// AVL Functions

/* Height of the node, 0 for empty subtree */
int avl_height(AVLnode* root) {
    if (root == NULL)
        return 0;
    return root->height;
}

/* Balance factor: height of right subtree minus height of left subtree */
int avl_balance(AVLnode* root) {
    if (root == NULL) {
        return 0;
    }
    return avl_height(root->right) - avl_height(root->left);
}

/* Creating a node is similar to BST, except that height is also set */
AVLnode* avl_create_node(char* key, SymbolData d) {
    AVLnode* new = (AVLnode*)malloc(sizeof(AVLnode));
    // check that malloc was successful
    if (!new) {
        error_report(ERR_INTERNAL, NO_POS, NO_POS); // malloc fail
        return NULL;
    }

    new->key = strdup(key);
    if (!new->key) {
        free(new);
        error_report(ERR_INTERNAL, NO_POS, NO_POS);
        return NULL;
    }

    new->data = d;
    new->height = 1;
    new->left = NULL;
    new->right = NULL;
    return new;
}

/* Right rotation: left child x becomes the new root of the subtree */
AVLnode* avl_rotate_right(AVLnode* y) {
    AVLnode* x = y->left;
    y->left = x->right;
    x->right = y;
    y->height = 1 + max(avl_height(y->left), avl_height(y->right));
    x->height = 1 + max(avl_height(x->left), avl_height(x->right));
    return x;
}

/* Left rotation: right child x becomes the new root of the subtree */
AVLnode* avl_rotate_left(AVLnode* y) {
    AVLnode* x = y->right;
    y->right = x->left;
    x->left = y;
    y->height = 1 + max(avl_height(y->left), avl_height(y->right));
    x->height = 1 + max(avl_height(x->left), avl_height(x->right));
    return x;
}

/** 
 * @brief Search - just like bst 
 * @param root - root of AVL tree
 * @param key - primary key for searching
 * @return */
AVLnode* avl_search_tree(AVLnode* root, char* key) {
    if (root == NULL) {
        return NULL;
    }
    int result = strcmp(key, root->key);
    if (result == 0) { // Root is what we're seeking
        return root;
    }
    if (result < 0) { // Search left
        return (avl_search_tree(root->left, key));
    }
    // Search right
    else {
        return (avl_search_tree(root->right, key));
    }
}

/** @brief Insert adds AVL factor to it */
AVLnode* avl_insert(AVLnode* root, char* key, SymbolData d, bool* success) {
    if (root == NULL) {
        AVLnode* new = avl_create_node(key, d);
        if (new == NULL) {
            *success = false; // Malloc failed
        }
        return new;
    }
    int result = strcmp(key, root->key);
    if (result == 0) {
        *success = false; // Duplicate found
        error_report(ERR_REDEFINITION, NO_POS, NO_POS);
        return root;
    }
    if (result < 0) { // Going left
        root->left = avl_insert(root->left, key, d, success);
    } else {
        if (result > 0) { // Going right
            root->right = avl_insert(root->right, key, d, success);
        }
    }

    if (!(*success)) {
        return root;
    }

    root->height = 1 + max(avl_height(root->left), avl_height(root->right)); // Change the height

    int balance = avl_balance(root);
    // Rotations
    if (balance < -1 && avl_balance(root->left) <= 0) // LL situation - both root and left child are heavy on the
                                                      // left. We need to do a right rotation
    {
        return avl_rotate_right(root);
    }
    if (balance > 1 && avl_balance(root->right) >= 0) // RR situation - root and right child are heavy on the
                                                      // right. We need to do a left rotation
    {
        return avl_rotate_left(root);
    }

    if (balance < -1 &&
        avl_balance(root->left) > 0) { // LR situation - root left heavy and left child right heavy. We need to do a
                                       // left rotation where left child of root becomes left child of its right child,
                                       // and then a regular right rotation to root.
        root->left = avl_rotate_left(root->left);
        return avl_rotate_right(root);
    }

    if (balance > 1 && avl_balance(root->right) < 0) // RL situation - root right heavy and right
                                                     // child left heavy. Mirroring a LR situation.
    {
        root->right = avl_rotate_right(root->right);
        return avl_rotate_left(root);
    }

    return root;
}

AVLnode* avl_max(AVLnode* root) {
    if (root == NULL || root->right == NULL) {
        return root;
    }

    return avl_max(root->right);
}

AVLnode* avl_delete(AVLnode* root, char* key) {
    if (root == NULL)
        return NULL; // empty subtree
    int result = strcmp(key, root->key);
    if (result < 0) { // Key is in left subtree
        root->left = avl_delete(root->left, key);
    }
    if (result > 0) { // Key is in right subtree
        root->right = avl_delete(root->right, key);
    }

    // Found node with that key

    // Doesn't have any children
    if (result == 0) {
        if ((root->left == NULL) && (root->right == NULL)) {
            free(root->key);
            free(root);
            return NULL;
        }

        // Only has one child
        if (root->left == NULL) { // Doesn't have left child
            AVLnode* onlyChild = root->right;
            free(root->key);
            free(root);
            return onlyChild;
        } else if (root->right == NULL) { // Doesn't have right child
            AVLnode* onlyChild = root->left;
            free(root->key);
            free(root);
            return onlyChild;
        }

        // Has both children
        if ((root->left != NULL) && (root->right != NULL)) {
            AVLnode* max = avl_max(root->left); // Finding maximum in left subtree
            root->key = max->key;
            root->data = max->data;
            root->left = avl_delete(root->left, max->key);
        }
    }

    root->height = 1 + max(avl_height(root->left), avl_height(root->right)); // Change the height

    int balance = avl_balance(root);
    // LL situation - both root and left child are heavy on the
    // left. We need to do a right rotation
    if (balance < -1 && avl_balance(root->left) <= 0) {
        return avl_rotate_right(root);
    }
    // RR situation - root and right child are heavy on the
    // right. We need to do a left rotation
    if (balance > 1 && avl_balance(root->right) >= 0) {
        return avl_rotate_left(root);
    }
    // LR situation - root left heavy and left child right heavy. We need to do a
    // left rotation where left child of root becomes left child of its right child,
    // and then a regular right rotation to root.
    if (balance < -1 && avl_balance(root->left) > 0) {
        root->left = avl_rotate_left(root->left);
        return avl_rotate_right(root);
    }
    // RL situation - root right heavy and right
    // child left heavy. Mirroring a LR situation.
    if (balance > 1 && avl_balance(root->right) < 0) {
        root->right = avl_rotate_right(root->right);
        return avl_rotate_left(root);
    }

    return root;
}

void avl_free_tree(AVLnode* root) {
    if (root == NULL)
        return;

    avl_free_tree(root->left);
    avl_free_tree(root->right);
    free(root->key);
    free(root);
}

// SYMTABLE FUNCTIONS
//  Initializes a symtable
void symtable_init(Symtable* table) { // Symtable consists of a scope stack for local symbols
                                      // (variables only) and an AVL tree for functions
    if (table == NULL)
        return;

    table->global_tree = NULL;
    init_stack(&table->scope_stack);
}

// Frees the whole symtable
void symtable_free(Symtable* table) {
    if (table == NULL)
        return;

    while (!is_empty_stack(&(table->scope_stack))) {
        symtable_leave_block(table);
    }

    avl_free_tree(table->global_tree);
    table->global_tree = NULL;
}

// We are entering a new, local scope
void symtable_enter_block(Symtable* table) {
    if (table == NULL)
        return;

    SData new_scope_data;
    new_scope_data.symbol = S_SCOPE;
    new_scope_data.type.scope_root = NULL;

    push_stack(&(table->scope_stack), new_scope_data);
}

// We are exiting the local scope
void symtable_leave_block(Symtable* table) {
    if (table == NULL || is_empty_stack(&(table->scope_stack)))
        return;
    // Get the AVL tree root of the current scope from the top of the stack
    SData top_data = get_stack_top(&(table->scope_stack));

    // Free all nodes in this scope's AVL tree to prevent memory leaks
    avl_free_tree(top_data.type.scope_root);

    pop_stack(&(table->scope_stack));
}

AVLnode* symtable_search_current_scope(Symtable* table, char* key) {
    if (table == NULL || is_empty_stack(&(table->scope_stack)))
        return NULL;

    SData top_data = get_stack_top(&(table->scope_stack));

    if (top_data.symbol != S_SCOPE)
        return NULL;

    // Searches only the current block's AVL tree root
    return avl_search_tree(top_data.type.scope_root, key);
}

AVLnode* symtable_search(Symtable* table, char* key) {
    if (table == NULL || key == NULL)
        return NULL;
    for (int i = table->scope_stack.top - 1; i >= 0;
         i--) { // Starts at top-1, because top is the first empty cell of the stack
        SData* cell = &(table->scope_stack.items[i]); // We go through from most nested scope to higher levels

        // Making sure the cell is a scope
        if (cell->symbol == S_SCOPE && cell->type.scope_root != NULL) {
            AVLnode* found = avl_search_tree(cell->type.scope_root, key);
            if (found != NULL) {
                return found; // Found
            }
        }
    }
    return avl_search_tree(table->global_tree, key); // If not found in local scopes, search global functions
}

bool symtable_insert(Symtable* table, char* key, SymbolData d) {
    if (table == NULL || key == NULL) {
        return false;
    }

    bool success = true;

    // Functions go into the global tree
    if (d.type == SYMBOL_FUNCTION) {
        table->global_tree = avl_insert(table->global_tree, key, d, &success);
        return success; // Returns false if it was a duplicate or malloc failed
    }

    // Variables go into the current local scope stack
    else if (d.type == SYMBOL_VARIABLE) {
        if (is_empty_stack(&(table->scope_stack))) {
            error_report(ERR_INTERNAL, NO_POS, NO_POS);
            return false; // Error: Declaring a variable outside any scope
        }

        SData* top_data = &(table->scope_stack.items[table->scope_stack.top - 1]); // Pointer to the stack cell, so we can
                                                                                   // modify the symtable directly

        if (top_data->symbol != S_SCOPE) {
            error_report(ERR_INTERNAL, NO_POS, NO_POS);
            return false;
        }

        top_data->type.scope_root = avl_insert(top_data->type.scope_root, key, d, &success);
        return success; // Returns false if duplicate or malloc failed
    }

    return false;
}

/* The following helper functions were developed
 * as needed while working with symtable */
bool symtable_is_constant(AVLnode* node) {
    if (node != NULL) {
        if (symtable_is_variable(node)) {
            return node->data.info.var.is_constant;
        } else {
            return false;
        }
    }
    return false;
}

bool symtable_is_function(AVLnode* node) {
    if (node != NULL) {
        if (node->data.type == SYMBOL_FUNCTION) {
            return true;
        } else {
            return false;
        }
    }
    return false;
}

bool symtable_is_variable(AVLnode* node) {
    if (node->data.type == SYMBOL_VARIABLE) {
        return true;
    } else {
        return false;
    }
}

DataType symtable_get_var_type(AVLnode* node) {
    if (node != NULL) {
        return node->data.info.var.datatype;
    }
    return UNKNOWN_TYPE;
}

int symtable_get_fun_param_num(AVLnode* node) {
    if (node != NULL) {
        return node->data.info.func.param_count;
    }
    return 0;
}

DataType symtable_get_param_type(AVLnode* node, int index) {
    if (node != NULL) {
        return node->data.info.func.param_list[index];
    }
    return UNKNOWN_TYPE;
}

DataType symtable_get_return_type(AVLnode* node) {
    if (node != NULL) {
        return node->data.info.func.return_type;
    }
    return UNKNOWN_TYPE;
}

SymbolData symtable_create_symdata_param(DataType data_type, bool is_contant, int scope_id) {
    /* Create symtable data element */
    SymbolData variable;
    /* Parameters are constants at the highest level of the scope */
    variable.type = SYMBOL_VARIABLE;
    variable.info.var.is_constant = is_contant;
    variable.info.var.datatype = data_type;
    variable.info.var.scope_id = scope_id;

    return variable;
}

SymbolData symtable_create_symdata_fun(int param_count, DataType data_type, DataType* param_type) {
    /* Create symtable data element */
    SymbolData function;
    /* Pass a param_count */
    function.info.func.param_count = param_count;
    /* Pass a return type */
    function.info.func.return_type = data_type;
    /* Pass a node type(in symtable only function or variable type) */
    function.type = SYMBOL_FUNCTION;
    for (int param_num = 0; param_num < param_count; param_num++) {
        /* Pass param types */
        function.info.func.param_list[param_num] = param_type[param_num];
    }
    return function;
}

ErrorCode symtable_rewrite_fun_type(Symtable* symtbl, char* fun_name, DataType new_type) {
    AVLnode* element = symtable_search(symtbl, fun_name);
    if (element == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    element->data.info.func.return_type = new_type;
    return ERR_OK;
}

int symtable_get_var_scope_id(AVLnode* node) {
    if (node != NULL && symtable_is_variable(node)) {
        return node->data.info.var.scope_id;
    }
    return -1;
}
