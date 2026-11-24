/**
 * @file symtable.c
 * @brief AVL tree data structure
 * @detail Implementations of AVL tree functions in context of symtable
 *
 * @author Sydorenko Yehor <xsydory00@stud.fit.vut.cz>
 * @coauthor Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-17
 */

#include "symtable.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

int max(int a, int b) { return (a > b) ? a : b; }

// AVL Functions

// Getting the height
int AVL_Height(AVLnode* root) {
    if (root == NULL)
        return 0;
    return root->height;
}

// Balance factor
int AVL_Balance(AVLnode* root) {
    if (root == NULL) {
        return 0;
    }
    return AVL_Height(root->right) - AVL_Height(root->left);
}

// Creating a node is similar to BST except with the inclusion of height
AVLnode* AVL_CreateNode(char* key, SymbolData d) {
    AVLnode* new = (AVLnode*)malloc(sizeof(AVLnode));
    // zkontrolovat úspěšnost operace malloc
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

AVLnode* AVL_RotateRight(AVLnode* y) {
    AVLnode* x = y->left;
    y->left = x->right;
    x->right = y;
    y->height = 1 + max(AVL_Height(y->left), AVL_Height(y->right));
    x->height = 1 + max(AVL_Height(x->left), AVL_Height(x->right));
    return x;
}

AVLnode* AVL_RotateLeft(AVLnode* y) {
    AVLnode* x = y->right;
    y->right = x->left;
    x->left = y;
    y->height = 1 + max(AVL_Height(y->left), AVL_Height(y->right));
    x->height = 1 + max(AVL_Height(x->left), AVL_Height(x->right));
    return x;
}

// Search - just like bst
AVLnode* AVL_SearchTree(AVLnode* root, char* key) {
    if (root == NULL) {
        return NULL;
    }
    int result = strcmp(key, root->key);
    if (result == 0) { // Root is what we're seeking
        return root;
    }
    if (result < 0) { // Search left
        return (AVL_SearchTree(root->left, key));
    }
    // Search right
    else {
        return (AVL_SearchTree(root->right, key));
    }
}

// Insert adds AVL factor to it
AVLnode* AVL_Insert(AVLnode* root, char* key, SymbolData d, bool* success) {
    if (root == NULL) {
        AVLnode* new = AVL_CreateNode(key, d);
        if (new == NULL) {
            *success = false; // Malloc failed
        }
        return new;
    }
    int result = strcmp(key, root->key);
    if (result == 0) {
        *success = false; // Duplicate found!!
        error_report(ERR_REDEFINITION, NO_POS, NO_POS);
        return root;
    }
    if (result < 0) { // Going left
        root->left = AVL_Insert(root->left, key, d, success);
    } else {
        if (result > 0) { // Going right
            root->right = AVL_Insert(root->right, key, d, success);
        }
    }

    if (!(*success)) {
        return root;
    }

    root->height = 1 + max(AVL_Height(root->left), AVL_Height(root->right)); // Change the height

    int balance = AVL_Balance(root);
    // Rotations
    if (balance < -1 && AVL_Balance(root->left) <= 0) // LL situation - both root and left child are heavy on the
                                                      // left. We need to do a right rotation
    {
        return AVL_RotateRight(root);
    }
    if (balance > 1 && AVL_Balance(root->right) >= 0) // RR situation - root and right child are heavy on the
                                                      // right. We need to do a left rotation
    {
        return AVL_RotateLeft(root);
    }

    if (balance < -1 &&
        AVL_Balance(root->left) > 0) { // LR situation - root left heavy and left child right heavy. We need to do a
                                       // left rotation where left child of root becomes left child of its right child,
                                       // and then a regular right rotation to root.
        root->left = AVL_RotateLeft(root->left);
        return AVL_RotateRight(root);
    }

    if (balance > 1 && AVL_Balance(root->right) < 0) // RL situation - root left heavy and right
                                                     // child left heavy. Mirroring a LR situation.
    {
        root->right = AVL_RotateRight(root->right);
        return AVL_RotateLeft(root);
    }

    return root;
}

AVLnode* AVL_Max(AVLnode* root) {
    if (root == NULL || root->right == NULL) {
        return root;
    }

    return AVL_Max(root->right);
}

AVLnode* AVL_Delete(AVLnode* root, char* key) {
    if (root == NULL)
        return NULL; // empty subtree
    int result = strcmp(key, root->key);
    if (result < 0) { // Key is in left subtree
        root->left = AVL_Delete(root->left, key);
    }
    if (result > 0) { // Key is in right subtree
        root->right = AVL_Delete(root->right, key);
    }

    // Found node with that key

    // Doesn't have any sons (or daughters)
    if (result == 0) {
        if ((root->left == NULL) && (root->right == NULL)) {
            free(root->key);
            free(root);
            return NULL;
        }

        // Only has one child
        if (root->left == NULL) { // Doesn't have left son
            AVLnode* onlyChild = root->right;
            free(root->key);
            free(root);
            return onlyChild;
        } else if (root->right == NULL) { // Doesn't have right son
            AVLnode* onlyChild = root->left;
            free(root->key);
            free(root);
            return onlyChild;
        }

        // Has both sons
        if ((root->left != NULL) && (root->right != NULL)) {
            AVLnode* max = AVL_Max(root->left); // Finding maximum
            root->key = max->key;
            root->data = max->data;
            root->left = AVL_Delete(root->left, max->key);
        }
    }

    root->height = 1 + max(AVL_Height(root->left), AVL_Height(root->right)); // Change the height

    int balance = AVL_Balance(root);

    if (balance < -1 && AVL_Balance(root->left) <= 0) // LL situation - both root and left child are heavy on the
                                                      // left. We need to do a right rotation
    {
        return AVL_RotateRight(root);
    }
    if (balance > 1 && AVL_Balance(root->right) >= 0) // RR situation - root and right child are heavy on the
                                                      // right. We need to do a left rotation
    {
        return AVL_RotateLeft(root);
    }

    if (balance < -1 &&
        AVL_Balance(root->left) > 0) { // LR situation - root left heavy and left child right heavy. We need to do a
                                       // left rotation where left child of root becomes left child of its right child,
                                       // and then a regular right rotation to root.
        root->left = AVL_RotateLeft(root->left);
        return AVL_RotateRight(root);
    }

    if (balance > 1 && AVL_Balance(root->right) < 0) // RL situation - root left heavy and right
                                                     // child left heavy. Mirroring a LR situation.
    {
        root->right = AVL_RotateRight(root->right);
        return AVL_RotateLeft(root);
    }

    return root;
}

void AVL_FreeTree(AVLnode* root) {
    if (root == NULL)
        return;

    AVL_FreeTree(root->left);
    AVL_FreeTree(root->right);
    free(root->key);
    free(root);
}

// SYMTABLE FUNCTIONS
//  Initializes a symtable
void Symtable_Init(Symtable* table) { // SYMTABLE CONSISTS OF A SCOPE STACK FOR LOCAL THINGS
                                      // (variables only here) and AVL TREE FOR FUNCTIONS
    if (table == NULL)
        return;

    table->global_tree = NULL;
    init_stack(&table->scope_stack);
}

// Free it up
void Symtable_Free(Symtable* table) {
    if (table == NULL)
        return;

    while (!is_empty_stack(&(table->scope_stack))) {
        Symtable_LeaveBlock(table);
    }

    AVL_FreeTree(table->global_tree);
    table->global_tree = NULL;
}

// We are entering a new, local scope
void Symtable_EnterBlock(Symtable* table) {
    if (table == NULL)
        return;

    SData new_scope_data;
    new_scope_data.symbol = S_SCOPE;
    new_scope_data.type.scope_root = NULL;

    push_stack(&(table->scope_stack), new_scope_data);
}

// We are exiting the local scope
void Symtable_LeaveBlock(Symtable* table) {
    if (table == NULL || is_empty_stack(&(table->scope_stack)))
        return;
    // Get the AVL tree root of the current scope from the top of the stack
    SData top_data = get_stack_top(&(table->scope_stack));

    // Free all nodes in this scope's AVL tree to prevent memory leaks
    AVL_FreeTree(top_data.type.scope_root);

    pop_stack(&(table->scope_stack));
}

AVLnode* Symtable_Search_CurrentScope(Symtable* table, char* key) {
    if (table == NULL || is_empty_stack(&(table->scope_stack)))
        return NULL;

    SData top_data = get_stack_top(&(table->scope_stack));

    if (top_data.symbol != S_SCOPE)
        return NULL;

    // Searches only the current block's AVL tree root
    return AVL_SearchTree(top_data.type.scope_root, key);
}

AVLnode* Symtable_Search(Symtable* table, char* key) {
    if (table == NULL || key == NULL)
        return NULL;
    for (int i = table->scope_stack.top - 1; i >= 0;
         i--) { // INITIALLY STARTS AT (..).top-1 because top is the empty peak of the stack
        SData* cell = &(table->scope_stack.items[i]); // We go through from most nested scope to higher levels

        // Making sure the cell is a scope
        if (cell->symbol == S_SCOPE && cell->type.scope_root != NULL) {
            AVLnode* found = AVL_SearchTree(cell->type.scope_root, key);
            if (found != NULL) {
                return found; // It iz found!!!!
            }
        }
    }
    return AVL_SearchTree(table->global_tree, key); // If local variables doesn't work, it searches for local functions
}

bool Symtable_Insert(Symtable* table, char* key, SymbolData d) {
    if (table == NULL || key == NULL) {
        return false;
    }

    bool success = true;

    // Functions go into the global tree
    if (d.type == Function_T) {
        table->global_tree = AVL_Insert(table->global_tree, key, d, &success);
        return success; // Returns false if it was a duplicate or malloc failed
    }

    // Variables go into the current local scope stack
    else if (d.type == Variable_T) {
        if (is_empty_stack(&(table->scope_stack))) {
            error_report(ERR_INTERNAL, NO_POS, NO_POS);
            return false; // Error: Declaring a variable outside any scope
        }

        SData* top_data = &(table->scope_stack.items[table->scope_stack.top - 1]); // We need such an ugly lil thing to
                                                                                   // directly to modify the symtable

        if (top_data->symbol != S_SCOPE) {
            error_report(ERR_INTERNAL, NO_POS, NO_POS);
            return false;
        }

        top_data->type.scope_root = AVL_Insert(top_data->type.scope_root, key, d, &success);
        return success; // Returns false if duplicate or malloc failed
    }

    return false;
}

/*Here are the following functions that were developed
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
        if (node->data.type == Function_T) {
            return true;
        } else {
            return false;
        }
    }
    return false;
}

bool symtable_is_variable(AVLnode* node) {
    if (node->data.type == Variable_T) {
        return true;
    } else {
        return false;
    }
}

data_t symtable_return_var_type(AVLnode* node) {
    if (node != NULL) {
        return node->data.info.var.datatype;
    }
    return UNKNOWN_t;
}

int symtable_return_fun_param_num(AVLnode* node) {
    if (node != NULL) {
        return node->data.info.func.param_count;
    }
    return 0;
}

data_t symtable_return_param_type(AVLnode* node, int index) {
    if (node != NULL) {
        return node->data.info.func.param_list[index];
    }
    return UNKNOWN_t;
}

data_t symtable_fun_return_type(AVLnode* node) {
    if (node != NULL) {
        return node->data.info.func.return_type;
    }
    return UNKNOWN_t;
}

SymbolData symtable_create_symdata_param(data_t data_type, bool is_contant) {
    /* Create symtable data element */
    SymbolData variable;
    /*Parameters are constants at the highest level of the scope*/
    variable.type = Variable_T;
    variable.info.var.is_constant = is_contant;
    variable.info.var.datatype = data_type;

    return variable;
}

SymbolData create_symdata_fun(int param_count, data_t data_type, data_t* param_type) {
    /* Create symtable data element */
    SymbolData function;
    /* Pass a param_count */
    function.info.func.param_count = param_count;
    /* Pass a return type */
    function.info.func.return_type = data_type;
    /* Pass a node type(in symtable only function or variable type) */
    function.type = Function_T;
    for (int param_num = 0; param_num < param_count; param_num++) {
        /* Pass param types */
        function.info.func.param_list[param_num] = param_type[param_num];
    }
    return function;
}

ErrorCode rewrite_fun_type(Symtable* symtbl, char* fun_name, data_t new_type) {
    AVLnode* element = Symtable_Search(symtbl, fun_name);
    if (element == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    element->data.info.func.return_type = new_type;
    return ERR_OK;
}
