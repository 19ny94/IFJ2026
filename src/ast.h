/**
 * @file ast.h
 * @brief Abstract Syntax Tree
 * @details TODO
 *
 * @author Yehor Sydorenko <xsydory00@stud.fit.vut.cz>
 * @date 2026-11-08
 */


 #include "scanner.h"
 #define MAX_CHILDREN 64 // TODO: Possibly dynamic list for these?



 typedef enum {Int_t, Double_t, String_t, Unit_t, Bool_t, UNKNOWN_t} data_t;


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
    AST_UNIT
} AstNodeType;

typedef struct astnode {
    AstNodeType type;
    int line;
    int column;
    data_t datatype;

    // TODO: fill this with THINGS!!!!!!!!
union {
        // AST_PROGRAM
        struct {
            struct astnode* functions[MAX_CHILDREN];
        } program;

        // AST_FUNDEF
        struct {
            char* name;
            struct astnode* params[MAX_CHILDREN];
        } fundef;

        // AST_BLOCK
        struct {
            struct astnode* statements[MAX_CHILDREN];
        } block;

        // AST_VAR
        struct {
            char* name;
        } var_decl;

        // AST_ASSIGN
        struct {

        } assign;

        // AST_IF
        struct {
        } if_stmt;

        // AST_WHILE
        struct {
        } while_stmt;

        // AST_RETURN
        struct {
        } return_stmt;

        // AST_CALL
        struct {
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
        } identifier;

    } data;
} ASTNode;

 
 
 ASTNode* ast_create_node(AstNodeType type, int line, int column);
 void ast_free(ASTNode* node);
 ASTNode* ast_MakeLeaf(AstNodeType type, int line, int column, TokenTypes lit_type, const char* value);
 ASTNode* ast_MakeTree(TokenTypes op, ASTNode* left, ASTNode* right, int line, int column);
