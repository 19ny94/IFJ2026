/**
 * @file ast.h
 * @brief Abstract Syntax Tree
 * @details Parses code into a tree structure, taking only semantically important data
 *
 * @author Yehor Sydorenko <xsydory00@stud.fit.vut.cz>
 * @date 2026-11-08
 */

#ifndef AST_H
#define AST_H

#include "scanner.h"
#define MAX_CHILDREN 64

typedef enum { INT_TYPE, DOUBLE_TYPE, STRING_TYPE, UNIT_TYPE, BOOL_TYPE, UNKNOWN_TYPE } DataType;

typedef enum {
    AST_PROGRAM,
    AST_FUNDEF,
    AST_BLOCK,
    AST_VAR,
    AST_ASSIGN,
    AST_IF,
    AST_WHILE,
    AST_RETURN,
    AST_CALL,
    AST_BINARY_OP,
    AST_UNARY_OP,
    AST_LITERAL,
    AST_IDENTIFIER,
    AST_UNIT,
    AST_CONVERT,
} AstNodeType;

/* For marker function as already checked or not
 * PROGRESS is case when function recurisive call itself */
typedef enum {
    NON_CHECKED,
    PROGRESS,
    CHECKED,
} FunctionStatus;

typedef struct astnode {
    AstNodeType type;
    int line;
    int column;
    DataType datatype;

    union {
        // AST_PROGRAM
        struct {
            int function_count;
            struct astnode* functions[MAX_CHILDREN];
        } program;

        // AST_FUNDEF
        struct {
            char* name;
            int param_count;
            struct astnode* params[MAX_CHILDREN];
            struct astnode* body;
            bool is_main;
            FunctionStatus status;
        } fundef;

        // AST_BLOCK
        struct {
            int stmt_count;
            struct astnode* statements[MAX_CHILDREN];
        } block;

        // AST_VAR
        struct {
            char* name;
            struct astnode* init_val;
            bool is_const;
            int scope_id;
        } var_decl;

        // AST_ASSIGN
        struct {
            char* name;
            struct astnode* body;
            int scope_id;
        } assign;

        // AST_IF
        struct {
            struct astnode* condition;
            struct astnode* then_branch;
            struct astnode* else_branch;
        } if_stmt;

        // AST_WHILE
        struct {
            struct astnode* condition;
            struct astnode* body;
        } while_stmt;

        // AST_RETURN
        struct {
            struct astnode* expr;
        } return_stmt;

        // AST_CALL
        struct {
            int arg_count;
            char* func_name;
            struct astnode* args[MAX_CHILDREN];
        } call;

        // AST_BINARY_OP
        struct {
            TokenTypes op_type;
            struct astnode* operand1;
            struct astnode* operand2;
        } binary_op;

        // AST_UNARY_OP
        struct {
            TokenTypes op_type;
            struct astnode* operand;
        } unary_op;

        // AST_LITERAL
        struct {
            TokenTypes literal_type; // TOKEN_INT, TOKEN_DOUBLE, TOKEN_STRING, etc.
            char* value_buffer;
        } literal;

        // AST_IDENTIFIER
        struct {
            char* name;
            int scope_id;
        } identifier;

        // AST_CONVERT
        struct {
            struct astnode* body;
        } convert;

    } data;
} ASTNode;

/**
 * @brief Creates an ast node
 * @param type What type of semantically important data we are working with
 * @param line Where is it (line)
 * @param column Where is it (column)
 */
ASTNode* ast_create_node(AstNodeType type, int line, int column);

/**
 * @brief Helper function for ast_tree to deal with nodes that have children (Parameters in functions)
 * @param count How many children
 * @param children Pointer to an array of babies
 */
void ast_free_children(int count, ASTNode** children);

/**
 * @brief Checks for the type it is working and frees accordingly
 * @param node Ast node we're destroying
 */
void ast_free(ASTNode* node);

/**
 * @brief Creates an ast node for childless nodes
 * @param type What type of semantically important data we are working with
 * @param line Where is it (line)
 * @param column Where is it (column)
 * @param lit_type Used for literals, it's to determine what type of token we're working with from scanner level
 * @param value It gets the raw text data to turn it into something appropriate depending on lit_type for literals, and
 * just the name for identifiers
 */
ASTNode* ast_make_leaf(AstNodeType type, int line, int column, TokenTypes lit_type, const char* value);

/**
 * @brief Creates an ast node for childful nodes
 * @param type What type of semantically important data we are working with
 * @param line Where is it (line)
 * @param column Where is it (column)
 * @param count How many children
 * @param children Pointer to an array of babies
 */
ASTNode* ast_make_tree(AstNodeType type, int line, int column, int child_count, ASTNode** children);

/**
 * @brief Adds a child to the list of a parent node
 * @details Supported parents and their lists:
 *          AST_PROGRAM - functions, AST_FUNDEF - params,
 *          AST_BLOCK - statements, AST_CALL - args.
 * @param parent   - Node that owns the list
 * @param children - Node to add
 * @return ERR_OK on success,
 *         ERR_INTERNAL if the list is full (MAX_CHILDREN) or parent type has no list
 */
ErrorCode ast_add_children(ASTNode* parent, ASTNode* children);

void ast_set_main_flag(ASTNode* node);

/**
 * @brief Find ASTNode of function by its name
 * @param node - Root node of the program
 * @param key - Name of the function
 * @returns ASTNode * compare_node - ASTNode pointer, or NULL if function wasn't found
 * */
ASTNode* ast_find_function(ASTNode* node, char* key);

/* AI use:
 * AI was used to create macro-frame based on terailed description
 * Used prompt: «Can you show how macros for checking NULL after node creation and for children capacity would look?
 *               As it Danil do in his parser.h»*/

/* Macro to control NULL pointer */
#define CHECK_NULL(ptr)                                                                                                \
    do {                                                                                                               \
        if ((ptr) == NULL) {                                                                                           \
            return error_report(ERR_INTERNAL, current_token.line, current_token.column);                               \
        }                                                                                                              \
    } while (0)

/* Macro to control child array capacity */
#define CHECK_CAPACITY(count)                                                                                          \
    do {                                                                                                               \
        if ((count) >= MAX_CHILDREN) {                                                                                 \
            return error_report(ERR_INTERNAL, NO_POS, NO_POS);                                                         \
        }                                                                                                              \
    } while (0)

#endif // AST_H
