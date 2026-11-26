/**
 * @file ast.c
 * @brief Abstract Syntax Tree
 * @details Generically makes a tree node or a leaf node just depending on the datatype it's working with
 *
 * @author Yehor Sydorenko <xsydory00@stud.fit.vut.cz>
 * @date 2026-11-08
 */

#include "ast.h"
#include <stdlib.h>
#include <string.h>

ASTNode* ast_create_node(AstNodeType type, int line, int column) {

    /* We create one node, but we to ensure that all unused memory is filled with zeros
     * We don't want to read random adress*/
    ASTNode* node = (ASTNode*)calloc(1, sizeof(ASTNode));
    if (!node) {
        return NULL;
    }

    // Initialize the common base fields
    node->type = type;
    node->line = line;
    node->column = column;
    node->datatype = UNKNOWN_TYPE;

    return node;
}

void ast_free_children(int count, ASTNode** children) {
    if (!children)
        return;
    for (int i = 0; i < count && i < MAX_CHILDREN; i++) {
        if (children[i] != NULL) {
            ast_free(children[i]);
        }
    }
}

void ast_free(ASTNode* node) {
    if (!node) {
        return;
    }

    // Wahoo
    switch (node->type) {
    case AST_PROGRAM:
        ast_free_children(node->data.program.function_count, node->data.program.functions);
        break;

    case AST_FUNDEF:
        free(node->data.fundef.name);
        ast_free_children(node->data.fundef.param_count, node->data.fundef.params);
        ast_free(node->data.fundef.body);
        break;

    case AST_BLOCK:
        ast_free_children(node->data.block.stmt_count, node->data.block.statements);
        break;

    case AST_VAR:
        free(node->data.var_decl.name);
        ast_free(node->data.var_decl.init_val);
        break;

    case AST_ASSIGN:
        free(node->data.assign.name);
        ast_free(node->data.assign.body);
        break;

    case AST_IF:
        ast_free(node->data.if_stmt.condition);
        ast_free(node->data.if_stmt.then_branch);
        ast_free(node->data.if_stmt.else_branch);
        break;

    case AST_WHILE:
        ast_free(node->data.while_stmt.condition);
        ast_free(node->data.while_stmt.body);
        break;

    case AST_RETURN:
        ast_free(node->data.return_stmt.expr);
        break;

    case AST_CALL:
        free(node->data.call.func_name);
        ast_free_children(node->data.call.arg_count, node->data.call.args);
        break;

    case AST_BINARY_OP:
        ast_free(node->data.binary_op.operand1);
        ast_free(node->data.binary_op.operand2);
        break;

    case AST_UNARY_OP:
        ast_free(node->data.unary_op.operand);
        break;

    case AST_LITERAL:
        free(node->data.literal.value_buffer);
        break;

    case AST_IDENTIFIER:
        free(node->data.identifier.name);
        break;

    case AST_CONVERT:
        ast_free(node->data.convert.body);
        break;

    default:
        break;
    }

    free(node);
}

ASTNode* ast_make_leaf(AstNodeType type, int line, int column, TokenTypes lit_type, const char* value) {
    ASTNode* node = ast_create_node(type, line, column);
    if (!node)
        return NULL;

    if (type == AST_LITERAL) {
        node->data.literal.literal_type = lit_type;
        node->data.literal.value_buffer = value ? strdup(value) : NULL;
    } else if (type == AST_IDENTIFIER) {
        node->data.identifier.name = value ? strdup(value) : NULL;
    }

    return node;
}

ASTNode* ast_make_tree(AstNodeType type, int line, int column, int child_count, ASTNode** children) {
    ASTNode* node = ast_create_node(type, line, column);
    if (!node)
        return NULL;

    /**
     *  Alright guys we've done, we've packed up our vans
     */
    switch (type) {
    case AST_PROGRAM:
        node->data.program.function_count = 0;
        for (int i = 0; i < child_count && i < MAX_CHILDREN; i++) {
            node->data.program.functions[i] = children[i];
            node->data.program.function_count++;
        }
        break;

    case AST_FUNDEF:
        node->data.fundef.param_count = 0;
        node->data.fundef.status = NON_CHECKED;
        for (int i = 0; i < child_count && i < MAX_CHILDREN; i++) {
            node->data.fundef.params[i] = children[i];
            node->data.fundef.param_count++;
        }
        break;

    case AST_BLOCK:
        node->data.block.stmt_count = 0;
        for (int i = 0; i < child_count && i < MAX_CHILDREN; i++) {
            node->data.block.statements[i] = children[i];
            node->data.block.stmt_count++;
        }
        break;

    case AST_CALL:
        node->data.call.arg_count = 0;
        for (int i = 0; i < child_count && i < MAX_CHILDREN; i++) {
            node->data.call.args[i] = children[i];
            node->data.call.arg_count++;
        }
        break;

    case AST_BINARY_OP:
        if (child_count >= 2) {
            node->data.binary_op.operand1 = children[0];
            node->data.binary_op.operand2 = children[1];
        }
        break;

    case AST_UNARY_OP:
        if (child_count >= 1) {
            node->data.unary_op.operand = children[0];
        }
        break;

    case AST_IF:
        if (child_count > 2) {
            node->data.if_stmt.condition = children[0];
            node->data.if_stmt.then_branch = children[1];
            node->data.if_stmt.else_branch = children[2];
        } else if (child_count > 1) {
            node->data.if_stmt.condition = children[0];
            node->data.if_stmt.then_branch = children[1];
        }
        break;

    case AST_WHILE:
        if (child_count > 1) {
            node->data.while_stmt.condition = children[0];
            node->data.while_stmt.body = children[1];
        }
        break;

    case AST_RETURN:
        if (child_count > 0)
            node->data.return_stmt.expr = children[0];
        break;

    case AST_VAR:
        if (child_count > 0)
            node->data.var_decl.init_val = children[0];
        break;

    case AST_ASSIGN:
        if (child_count > 0)
            node->data.assign.body = children[0];
        break;

    case AST_CONVERT:
        if (child_count > 0)
            node->data.convert.body = children[0];
        break;

    default:
        break;
    }

    return node;
}

ErrorCode ast_add_children(ASTNode* parent, ASTNode* children) {
    if (parent->type == AST_FUNDEF) {
        CHECK_CAPACITY(parent->data.fundef.param_count);
        parent->data.fundef.params[parent->data.fundef.param_count] = children;
        parent->data.fundef.param_count++;
    } else if (parent->type == AST_PROGRAM) {
        CHECK_CAPACITY(parent->data.program.function_count);
        parent->data.program.functions[parent->data.program.function_count] = children;
        parent->data.program.function_count++;
    } else if (parent->type == AST_BLOCK) {
        CHECK_CAPACITY(parent->data.block.stmt_count);
        parent->data.block.statements[parent->data.block.stmt_count] = children;
        parent->data.block.stmt_count++;
    } else if (parent->type == AST_CALL) {
        CHECK_CAPACITY(parent->data.call.arg_count);
        parent->data.call.args[parent->data.call.arg_count] = children;
        parent->data.call.arg_count++;
    } else {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    return ERR_OK;
}

/**
 * @brief Find ASTNode of function by its' name
 * @param ASTNode *node
 * @param char *key
 * @returns ASTNode * compare_node - ASTNode pointer
 * */
ASTNode* ast_find_function(ASTNode* node, char* key) {

    ASTNode* compare_node;
    if (node != NULL && node->type == AST_PROGRAM) {
        /* For every function node */
        for (int i = 0; i < node->data.program.function_count; i++) {
            compare_node = node->data.program.functions[i];
            /* Null pointer control*/
            if (compare_node == NULL) {
                return NULL;
            }
            /* Their names are the same */
            if (strcmp(key, compare_node->data.fundef.name) == 0) {
                /* Return found node */
                return compare_node;
            }
        }
    }
    return NULL;
}

void ast_set_main_flag(ASTNode* node) { node->data.fundef.is_main = true; }
