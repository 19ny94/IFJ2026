/**
 * @file ast.h
 * @brief Abstract Syntax Tree
 * @details TODO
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
    node->datatype = UNKNOWN_t;

    /**
     * TODO: we have to do the case by case basis, but since there is no "filling" for everything yet, we'll leave as is
     * So, imagine there being a lot more
     * :)
     */

    return node;
}

void ast_free(ASTNode* node) {
    if (!node) {
        return;
    }

    /**
     * TODO: Case by case here, we will be recursively calling for everything that comes in multiples
     * (Params in function i think go here?)
     */
    free(node);
}


ASTNode* ast_MakeLeaf(AstNodeType type, int line, int column, TokenTypes lit_type, const char* value){
    ASTNode* node = ast_create_node(type, line, column);
    if (!node) return NULL;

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
    if (!node) return NULL;

    /**
     *  This for when the thing has children, we map those onto it
     *  TODO: Another case by case, depends on what type, think and fill out;
     */ 
    switch (type) {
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
    }

    return node;
}
