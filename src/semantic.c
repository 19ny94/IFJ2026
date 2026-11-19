/**
 * @file semantic.c
 * @brief Implementation semantic actions
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-18
 */
#include "ast.h"
#include "error.h"
#include "parser.h"
#include "symtable.h"

typedef enum {
    SCOPE_GLOBAL,
    SCOPE_LOCAL,
} ScopeType;

static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode* node);
static ErrorCode create_symdata_fun(ASTNode* node, SymbolData* symdata);
static ErrorCode main_fun_treatment(ASTNode* node);
static ErrorCode block_symtable_filling(Symtable* symtbl, ASTNode* node);
static ErrorCode create_symdata_param(ASTNode* node, SymbolData* symdata);
static ErrorCode fun_body_filling(Symtable* symtbl, ASTNode* node);
static ErrorCode create_symdata_var(ASTNode* node, SymbolData* symdata);
static ErrorCode redefinition_check(Symtable* symtbl, char* key, bool scope);
static bool is_numeric(data_t t);
static ErrorCode expr_treatment(Symtable* symtl, ASTNode* node, data_t* type);
static data_t token_to_symtable_type_convert(TokenTypes token);
static bool is_math_or_concat_op(TokenTypes op);
static bool is_relational_op(TokenTypes op);

ErrorCode semantic_action(ASTNode* node) {
    /* Create and init symtable stucture */
    Symtable symtbl;
    Symtable_Init(&symtbl);
    CHECK(fun_symtable_filling(&symtbl, node));

    Symtable_Free(&symtbl);
    return ERR_OK;
}

static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode* node) {

    if (node->type == AST_PROGRAM) {
        /* Fill symtable with functions from AST */
        for (int fun_num = 0; fun_num < node->data.program.function_count; fun_num++) {
            ASTNode* current_fun = node->data.program.functions[fun_num];
            /* Funciton redefinition check */
            CHECK(redefinition_check(symtbl, current_fun->data.fundef.name, SCOPE_GLOBAL));

            /*Create symtable item with function */
            SymbolData symdata;
            CHECK(create_symdata_fun(current_fun, &symdata));

            /* if insert unsuccess for some reason */
            if (Symtable_Insert(symtbl, current_fun->data.fundef.name, symdata) == false) {
                return ERR_INTERNAL;
            }
            /* if funcion main at the same time - do main treamemt */
            if (current_fun->data.fundef.is_main == true) {
                CHECK(main_fun_treatment(current_fun));
            }
        }
    }

    return ERR_OK;
}

/* Main return type and parametrs treatment */
static ErrorCode main_fun_treatment(ASTNode* node) {
    /* Main function according to specification must hasn't any arguments*/
    if (node->data.fundef.param_count != 0) {
        return error_report(ERR_CALL_ARGS, NO_POS, NO_POS);
        /* Main function according to specification must has an Unit return type*/
    } else if (node->datatype != Unit_t) {
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }
    return ERR_OK;
}

static ErrorCode create_symdata_fun(ASTNode* node, SymbolData* symdata) {
    if (node->type == AST_FUNDEF) {
        /* Pass a param_count */
        symdata->info.func.param_count = node->data.fundef.param_count;
        /* Pass a return type */
        symdata->info.func.return_type = node->datatype;
        /* Pass a node type(in symtable only function or variable type) */
        symdata->type = Function_T;
        for (int param_num = 0; param_num < symdata->info.func.param_count; param_num++) {
            /* Pass param types */
            symdata->info.func.param_list[param_num] = node->data.fundef.params[param_num]->datatype;
        }
    }
    return ERR_OK;
}

static ErrorCode create_symdata_param(ASTNode* node, SymbolData* symdata) {
    if (node != NULL) {
        /*Parameters are constants at the highest level of the scope*/
        symdata->type = Variable_T;
        symdata->info.var.is_constant = true;
        symdata->info.var.datatype = node->datatype;
    }
    return ERR_OK;
}

static ErrorCode block_symtable_filling(Symtable* symtbl, ASTNode* node) {
    if (node != NULL && node->type == AST_BLOCK) {

        /* From Leo's feedback:
         * Every block can have its' own scope */
        Symtable_EnterBlock(symtbl);

        for (int stmt_num = 0; stmt_num < node->data.block.stmt_count; stmt_num++) {
            ASTNode* current_stmt = node->data.block.statements[stmt_num];

            if (current_stmt == NULL) {
                continue;
            }

            /* variable declaration */
            if (current_stmt->type == AST_VAR) {
                /* search variable in current scope */
                CHECK(redefinition_check(symtbl, current_stmt->data.var_decl.name, SCOPE_LOCAL));

                /* Create Symtable object */
                SymbolData symdata;
                symdata.type = Variable_T;
                symdata.info.var.is_constant = current_stmt->data.var_decl.is_const;
                symdata.info.var.datatype = current_stmt->datatype;

                /* if insert is unsuccess for some reason */
                if (Symtable_Insert(symtbl, current_stmt->data.var_decl.name, symdata) == false) {
                    return ERR_INTERNAL;
                }
            }
        }

        /* clean current scope */
        Symtable_LeaveBlock(symtbl);
    }

    return ERR_OK;
}

static ErrorCode fun_body_filling(Symtable* symtbl, ASTNode* node) {

    if (node != NULL && node->type == AST_FUNDEF) {

        /* Create scope for parametrs of function */
        Symtable_EnterBlock(symtbl);
        for (int param_num = 0; param_num < node->data.fundef.param_count; param_num++) {
            ASTNode* current_param = node->data.fundef.params[param_num];
            if (current_param == NULL) {
                return ERR_INTERNAL;
            }
            /* If function was declarated before */
            CHECK(redefinition_check(symtbl, current_param->data.identifier.name, SCOPE_LOCAL));

            /* Create item in symtable for every function parametr */
            SymbolData symdata;
            CHECK(create_symdata_param(current_param, &symdata));

            /* if insert is unsuccess for some reason */
            if (Symtable_Insert(symtbl, current_param->data.identifier.name, symdata) == false) {
                return ERR_INTERNAL;
            }
        }

        if (node->data.fundef.body != NULL) {

            ErrorCode err = block_symtable_filling(symtbl, node->data.fundef.body);
            if (err != ERR_OK) {
                return err;
            }
        }

        Symtable_LeaveBlock(symtbl);
    }
    return ERR_OK;
}

static ErrorCode var_decl_treatment(Symtable* symtbl, ASTNode* node) {

    /* If current node is variable */
    if (node != NULL && node->type == AST_VAR) {

        /*if it was declarated in current scope */
        CHECK(redefinition_check(symtbl, node->data.var_decl.name, SCOPE_LOCAL));

        if (node->data.var_decl.init_val == NULL) {
            return error_report(ERR_TYPE, NO_POS, NO_POS);
        }

        data_t init_type = UNKNOWN_t;
        CHECK(expr_treatment(symtbl, node->data.var_decl.init_val, &init_type));

        if (init_type == UNKNOWN_t || init_type == Unit_t) {
            return error_report(ERR_TYPE, NO_POS, NO_POS);
        }

        if (node->datatype != UNKNOWN_t && node->datatype != init_type) {
            return error_report(ERR_TYPE, NO_POS, NO_POS);
        }

        node->datatype = init_type;

        SymbolData symdata;
        symdata.type = Variable_T;
        symdata.info.var.is_constant = node->data.var_decl.is_const;
        symdata.info.var.datatype = init_type;

        if (Symtable_Insert(symtbl, node->data.var_decl.name, symdata) == false) {
            return ERR_INTERNAL;
        }
    }

    return ERR_OK;
}

/* Check if in current scope item with same name was already declarete */
static ErrorCode redefinition_check(Symtable* symtbl, char* key, bool scope) {
    /* Search global or in current scope */
    if (scope == SCOPE_GLOBAL) {
        if (Symtable_Search(symtbl, key) != NULL) {
            return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
        }
    } else {
        if (Symtable_Search_CurrentScope(symtbl, key) != NULL) {
            return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
        }
    }
    return ERR_OK;
}

/*Are the operators we're working with numbers here*/
static bool is_numeric(data_t t){
    return t == Int_t || t == Double_t;
}

/*Is the operator we're working with one of relation*/
static bool is_relational_op(TokenTypes op) {
    return op == TOKEN_LT || op == TOKEN_LE ||
           op == TOKEN_GT || op == TOKEN_GE ||
           op == TOKEN_EQ || op == TOKEN_NEQ;
}
/* or **maths** */
static bool is_math_or_concat_op(TokenTypes op) {
    return op == TOKEN_PLUS || op == TOKEN_MINUS ||
           op == TOKEN_MUL || op == TOKEN_DIV;
}

/* Is the big one gotta eat the small one */
static data_t numeric_result_type(data_t a, data_t b) {
    return (a == Double_t || b == Double_t) ? Double_t : Int_t;
}

/*Helper function: working with literal*/
static ErrorCode literal_expr_treatment(ASTNode* node, data_t* type) {
    /*Detect the datatype*/
    data_t lit_type = token_to_symtable_type_convert(node->data.literal.literal_type);
    if (lit_type == UNKNOWN_t) {
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }
    *type = lit_type;
    node->datatype = *type;
    return ERR_OK;
}

/*Helper function: Identifier*/
static ErrorCode identifier_expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    AVLnode* entry = Symtable_Search(symtl, node->data.identifier.name);
    if (entry == NULL) {
        return error_report(ERR_UNDEFINED, NO_POS, NO_POS);
    }
    if (entry->data.type == Function_T) {
        return error_report(ERR_UNDEFINED, NO_POS, NO_POS);
    }
    if (entry->data.info.var.datatype == UNKNOWN_t) {
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }
    *type = entry->data.info.var.datatype;
    node->datatype = *type;
    return ERR_OK;
}

/*Helper function: Unary expression(-)*/
static ErrorCode unary_expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    data_t operand = UNKNOWN_t;
    CHECK(expr_treatment(symtl, node->data.unary_op.operand, &operand));

    if (!is_numeric(operand)) {
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }

    *type = operand;
    node->datatype = *type;
    return ERR_OK;
}

/*Helper function: Binary expression, maths*/
static ErrorCode binary_expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    data_t left = UNKNOWN_t;
    data_t right = UNKNOWN_t;

    CHECK(expr_treatment(symtl, node->data.binary_op.operand1, &left));
    CHECK(expr_treatment(symtl, node->data.binary_op.operand2, &right));

    /* If it's still unknown or Unit - invalid operand */
    if (left == UNKNOWN_t || right == UNKNOWN_t || left == Unit_t || right == Unit_t) {
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }

    /* Concatenation */
    if (node->data.binary_op.op_type == TOKEN_PLUS &&
        left == String_t && right == String_t) {
        *type = String_t;
        node->datatype = *type;
        return ERR_OK;
    }

    /* Normal maths */
    if (is_math_or_concat_op(node->data.binary_op.op_type) &&
        is_numeric(left) && is_numeric(right)) {
        *type = numeric_result_type(left, right);
        node->datatype = *type;
        return ERR_OK;
    }

    return error_report(ERR_TYPE, NO_POS, NO_POS);
}

/* Helper function : Binary op, relation */
static ErrorCode rel_expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    data_t left = UNKNOWN_t;
    data_t right = UNKNOWN_t;

    /* expr_treatment rejects nested relational ops, preventing a < b < c */
    CHECK(expr_treatment(symtl, node->data.binary_op.operand1, &left));
    CHECK(expr_treatment(symtl, node->data.binary_op.operand2, &right));

    if (left == UNKNOWN_t || right == UNKNOWN_t || left == Unit_t || right == Unit_t) {
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }

    TokenTypes op = node->data.binary_op.op_type;
    bool valid = false;

    if (is_numeric(left) && is_numeric(right)) {
        valid = true;
    } else if (op == TOKEN_EQ || op == TOKEN_NEQ) {
        valid = (left == right);
    } else {
        /* TOKEN_LT, TOKEN_LE, TOKEN_GT, TOKEN_GE */
        valid = (left == String_t && right == String_t);
    }

    if (!valid) {
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }

    node->datatype = Bool_t;
    *type = Bool_t;
    return ERR_OK;

}

/* Post-Order expression treatment */
static ErrorCode expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    if (node == NULL || type == NULL) {
        return ERR_INTERNAL;
    }

    *type = UNKNOWN_t;

    if (node->type == AST_BINARY_OP) {
        TokenTypes op = node->data.binary_op.op_type;
        if (is_math_or_concat_op(op)) {
            return binary_expr_treatment(symtl, node, type);
        }
        if (is_relational_op(op)) {
            return rel_expr_treatment(symtl, node, type);
        }
        if (is_logical_binary_op(op)) {
            return logical_binary_expr_treatment(symtl, node, type);
        }
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }
    if (node->type == AST_UNARY_OP) {
        return unary_expr_treatment(symtl, node, type);
    }
    if (node->type == AST_LITERAL) {
        return literal_expr_treatment(node, type);
    }
    if (node->type == AST_IDENTIFIER) {
        return identifier_expr_treatment(symtl, node, type);
    }

    return error_report(ERR_TYPE, NO_POS, NO_POS);
}

/* Token literals type to data_t types */
static data_t token_to_symtable_type_convert(TokenTypes token) {
    switch (token) {
    case (TOKEN_INT_NUMBER):
        return Int_t;
    case (TOKEN_DOUBLE_NUMBER):
        return Double_t;
    case (TOKEN_STRING_LITERAL):
        return String_t;
    default:
        return UNKNOWN_t;
    }
}
