/**
 * @file semantic.c
 * @brief Implementation semantic actions
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @coauthor Yehor Sydorenko <xsydory00@stud.fit.vut.cz>
 * @date 2026-11-18
 */
#include "semantic.h"
#include "ast.h"
#include "error.h"
#include "parser.h"
#include "symtable.h"

/* Number of functions built-in IFJ26*/
#define NUM_OF_BUILTIN_FUN 10

/* Macro for symtable function */
#define CONSTANT 1

/* Scope parametr
 * SCOPE_GLOBAL - search in all symtable *
 * SCOPE_LOCAL - search in current scope */
typedef enum {
    SCOPE_GLOBAL,
    SCOPE_LOCAL,
} ScopeType;

static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode* node);
static ErrorCode main_fun_treatment(ASTNode* node);
static ErrorCode block_symtable_filling(Symtable* symtbl, ASTNode* node, data_t* return_type);
static ErrorCode fun_body_filling(Symtable* symtbl, ASTNode* node);
static ErrorCode redefinition_check(Symtable* symtbl, char* key, bool scope);
static bool is_numeric(data_t t);
static ErrorCode expr_treatment(Symtable* symtl, ASTNode* node, data_t* type);
static data_t token_to_symtable_type_convert(TokenTypes token);
static ErrorCode insert_variable(Symtable* symtbl, ASTNode* current_stmt);
static ErrorCode var_decl_treatment(Symtable* symtbl, ASTNode* node);
static ErrorCode assign_treatment(Symtable* symtbl, ASTNode* node);
static ErrorCode fun_body_check(Symtable* symtbl, ASTNode* node);
static ErrorCode if_treatment(Symtable* symtbl, ASTNode* node, data_t* return_type);
static ErrorCode call_treatment(Symtable* symtbl, ASTNode* node, data_t* return_type);
static ErrorCode while_treatment(Symtable* symtbl, ASTNode* node);
static ErrorCode return_treatment(Symtable* symtbl, ASTNode* node, data_t function_return_type);
static ErrorCode insert_builtin_functions(Symtable* symtbl);
static ErrorCode builtin_fun_item(SymbolData* sym_data, BuiltinFuncion function);
static ErrorCode param_add(ASTNode* node, SymbolData* symdata);
static ErrorCode derive_funcall_type(ASTNode* node, AVLnode* fun_node, Symtable* symtbl, data_t* return_type);

// clang-format off

/* AI use:
 * AI was used to start this structure.
 * Used prompt: «Show how to declare and initialize an array of structures (table of built-in functions),
 *               do it abstructly, so that this might serve as advice»
 *
 *              «How to handle the Any parameter type of print/toStr in call_treatment?» */

static const BuiltinFuncion function[] = {
    /* Print exactly one value
     * UNKNOWN_t because can get any type as parametr*/
    {"print",      1, {UNKNOWN_t},              Unit_t},
    {"readLine",   0, {0},                      String_t},
    {"readInt",    0, {0},                      Int_t},
    {"readDouble", 0, {0},                      Double_t},
    {"toStr",      1, {UNKNOWN_t},              String_t},
    {"toInt",      1, {Double_t},               Int_t},
    {"strLength",  1, {String_t},               Int_t},
    {"subStr",     3, {String_t, Int_t, Int_t}, String_t},
    {"ord",        2, {String_t, Int_t},        Int_t},
    {"chr",        1, {Int_t},                  String_t}

};
// clang-format on

/* AI use:
 * AI purpose create global variable to storage current function return type to compare
 * Used prompt: «What should be the third argument of return_treatment — how to get the return type of the current
 * function?»
 *
 * static here for two reason:
 * 1.prevence "multiple definition" error
 * 2. Obviosly, who change and work with them */
static data_t current_return_type;
/* Root node of the program (AST_PROGRAM)
 * Set once in semantic_action, before both passes
 * Used to find function definition by name, when a function without
 * declared return type is called before its body was checked */
static ASTNode* program_node;
static bool is_math_or_concat_op(TokenTypes op);
static bool is_relational_op(TokenTypes op);

ErrorCode semantic_action(ASTNode* node) {

    /* Pass a pointer, which point to program node */
    program_node = node;
    /* Create and init symtable stucture */
    Symtable symtbl;
    Symtable_Init(&symtbl);
    /*Insert all built-in functions */
    CHECK(insert_builtin_functions(&symtbl));
    /*First passing*/
    CHECK(fun_symtable_filling(&symtbl, node));
    /*Second passing*/
    CHECK(fun_body_check(&symtbl, node));

    Symtable_Free(&symtbl);
    return ERR_OK;
}

/**
 * @brief First pass for symtable
 * @details Function can be called after it used. For example, in case:
 *
 *          def mul(a: Int, b: Int, times: Int) =
 *            while times != 0 do
 *              add(a,b)
 *
 *          def add(a: Int, b: Int)
 *
 *          with only one pass symtable can't control function arguments.
 *          First pass is designed for function headers
 *  @param Symtable* symtbl - Symtable structure
 *  @param ASTNode* node - ASTNode structure
 *  @return ERR_OK - if success
 *          ERR_INTERNAL - internal error
 *          ERR_REDEFINITION - insert a function that is already present in the table
 */
static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode* node) {

    if (node->type == AST_PROGRAM) {
        /* Fill symtable with functions from AST */
        for (int fun_num = 0; fun_num < node->data.program.function_count; fun_num++) {
            ASTNode* current_fun = node->data.program.functions[fun_num];
            /* Funciton redefinition check */
            CHECK(redefinition_check(symtbl, current_fun->data.fundef.name, SCOPE_GLOBAL));
            /*Create symtable item with function */
            SymbolData symdata;
            CHECK(param_add(current_fun, &symdata));
            /* if insert unsuccess for some reason */
            if (Symtable_Insert(symtbl, current_fun->data.fundef.name, symdata) == false) {
                return error_report(ERR_INTERNAL, NO_POS, NO_POS);
            }
        }
    }

    return ERR_OK;
}

/**
 * @brief Control main function annotation
 * @details main function, according to specification,
 *          must has return type Unit and has no parameters
 *
 * @return ERR_OK - if success
 *         ERR_TYPE - wrong return type
 *         ERR_CALL_ARGS - wrong return type
 */
static ErrorCode main_fun_treatment(ASTNode* node) {
    /* Main function according to specification must hasn't any arguments*/
    if (node->data.fundef.param_count != 0) {
        return error_report(ERR_CALL_ARGS, node->line, node->column);
        /* Main function according to specification must has an Unit return type*/
    } else if (node->datatype != Unit_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    return ERR_OK;
}

/**
 * @brief Fill symtable with block content and do treatment
 * @details Depending on the ASTNode type do corresponding contols
 *
 * @param Symtable* symtbl - Symtable structure
 * @param ASTNode* node - ASTNode structure
 * @returns ERR_OK - if success
 *          else - in error cases
 *
 * */
static ErrorCode block_symtable_filling(Symtable* symtbl, ASTNode* node, data_t* return_type) {

    if (node != NULL && node->type == AST_BLOCK) {

        /* From Leo's feedback:
         * Every block can have its' own scope (even main block(main i mean not subblock))*/
        Symtable_EnterBlock(symtbl);

        /* For every statement in block*/
        for (int stmt_num = 0; stmt_num < node->data.block.stmt_count; stmt_num++) {
            ASTNode* current_stmt = node->data.block.statements[stmt_num];

            /* If node is empty */
            if (current_stmt == NULL) {
                continue;
            }
            /* variable declaration */
            if (current_stmt->type == AST_VAR) {
                CHECK(var_decl_treatment(symtbl, current_stmt));
                *return_type = Unit_t;
                /* assignment */
            } else if (current_stmt->type == AST_ASSIGN) {
                CHECK(assign_treatment(symtbl, current_stmt));
                *return_type = Unit_t;
                /* if statement */
            } else if (current_stmt->type == AST_IF) {
                CHECK(if_treatment(symtbl, current_stmt, return_type));
                /* function call statement */
            } else if (current_stmt->type == AST_CALL) {
                CHECK(call_treatment(symtbl, current_stmt, return_type));
                /* while statement */
            } else if (current_stmt->type == AST_WHILE) {
                CHECK(while_treatment(symtbl, current_stmt));
                *return_type = Unit_t;
                /* return statment */
            } else if (current_stmt->type == AST_RETURN) {
                CHECK(return_treatment(symtbl, current_stmt, current_return_type));
                *return_type = current_return_type;
                /* For expressions in block */
            } else {
                CHECK(expr_treatment(symtbl, current_stmt, return_type));
            }
        }
        /* clean current scope */
        Symtable_LeaveBlock(symtbl);
    }
    return ERR_OK;
}

/**
 * @brief Symtable filling with function body contant
 * @details Insert function parameters to Symtable, derive function return type
 *          Depending on the function body(block, call/expr) - do corresponding controls
 * @param Symtable *symtbl - Symtable structure
 * @param ASTNode *node    - ASTNode stucture
 * @return ERR_OK - if success
 *         else - in error cases
 * */
static ErrorCode fun_body_filling(Symtable* symtbl, ASTNode* node) {

    /* NULL and type pointer controls */
    if (node != NULL && node->type == AST_FUNDEF) {

        /* Create scope for parametrs of function */
        Symtable_EnterBlock(symtbl);

        /* Function status is PROGRESS */
        node->data.fundef.status = PROGRESS;

        /* For each parametr in function */
        for (int param_num = 0; param_num < node->data.fundef.param_count; param_num++) {
            ASTNode* current_param = node->data.fundef.params[param_num];

            /* Null pointer control */
            if (current_param == NULL) {
                return error_report(ERR_INTERNAL, node->line, node->column);
            }

            /* If function was declarated before */
            CHECK(redefinition_check(symtbl, current_param->data.identifier.name, SCOPE_LOCAL));
            /* Create item in symtable for every function parametr */
            SymbolData symdata = symtable_create_symdata_param(current_param->datatype, CONSTANT);

            /* if insert is unsuccess for some reason */
            if (Symtable_Insert(symtbl, current_param->data.identifier.name, symdata) == false) {
                return error_report(ERR_INTERNAL, node->line, node->column);
            }
        }

        /* Pass a node type */
        current_return_type = node->datatype;

        data_t return_type = UNKNOWN_t;

        /* Null pointer check */
        if (node->data.fundef.body != NULL) {

            /* Function body can be either block or call/expresson(parser processes two in one fun)*/
            if (node->data.fundef.body->type == AST_BLOCK) {
                CHECK(block_symtable_filling(symtbl, node->data.fundef.body, &return_type));
            } else if (node->data.fundef.body->type == AST_CALL) {
                CHECK(call_treatment(symtbl, node->data.fundef.body, &return_type));
            } else {
                CHECK(expr_treatment(symtbl, node->data.fundef.body, &return_type));
            }
        }
        /* If type is known, but not same with derived from body */
        if (current_return_type != UNKNOWN_t && return_type != current_return_type) {
            return error_report(ERR_TYPE, node->line, node->column);
        }
        /* If return type is unknown - we derived it */
        if (current_return_type == UNKNOWN_t) {
            node->datatype = return_type;
            CHECK(rewrite_fun_type(symtbl, node->data.fundef.name, return_type));
        }

        /* if funcion main at the same time - do main treamemt */
        if (node->data.fundef.is_main == true) {
            CHECK(main_fun_treatment(node));
        }

        /* Function status is CHECKED */
        node->data.fundef.status = CHECKED;

        /* clean current scope */
        Symtable_LeaveBlock(symtbl);
    }
    return ERR_OK;
}

/**
 * @brief Variable declaration treaments
 * @parma Symtable *symtbl - Symtable structure
 * @parma ASTNode *node    - ASTNode structure
 * @return ERR_OK - if success
 *         ERR_TYPE - in error type cases
 * */
static ErrorCode var_decl_treatment(Symtable* symtbl, ASTNode* node) {

    /* If current node is variable */
    if (node != NULL && node->type == AST_VAR) {

        /*if it was declarated in current scope */
        CHECK(redefinition_check(symtbl, node->data.var_decl.name, SCOPE_LOCAL));

        /* Try to derive type from expression on right side */
        data_t init_type = UNKNOWN_t;
        CHECK(expr_treatment(symtbl, node->data.var_decl.init_val, &init_type));

        /* If type still unrecognized - that means, that we can't derive it - error */
        if (init_type == UNKNOWN_t) {
            return error_report(ERR_TYPE, node->line, node->column);
        }

        /* If the variable type was specified, but expression is don't match:
         * Attempt to assign the wrong type to a variable */
        if (node->datatype != UNKNOWN_t && node->datatype != init_type) {
            return error_report(ERR_TYPE, node->line, node->column);
        }

        /* Else - we derived variable type */
        node->datatype = init_type;

        /* Create and insert variable */
        CHECK(insert_variable(symtbl, node));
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
static bool is_numeric(data_t t) { return t == Int_t || t == Double_t; }

/*Is the operator we're working with one of relation*/
static bool is_relational_op(TokenTypes op) {
    return op == TOKEN_LESS || op == TOKEN_LESS_EQUAL || op == TOKEN_GREATER || op == TOKEN_GREATER_EQUAL ||
           op == TOKEN_EQ || op == TOKEN_NEQ;
}
/* or **maths** */
static bool is_math_or_concat_op(TokenTypes op) {
    return op == TOKEN_PLUS || op == TOKEN_MINUS || op == TOKEN_MUL || op == TOKEN_SLASH;
}

/* Is the big one gotta eat the small one */
static data_t numeric_result_type(data_t a, data_t b) { return (a == Double_t || b == Double_t) ? Double_t : Int_t; }

/*Helper function: working with literal*/
static ErrorCode literal_expr_treatment(ASTNode* node, data_t* type) {

    /*Detect the datatype*/
    data_t lit_type = token_to_symtable_type_convert(node->data.literal.literal_type);
    /* With literals we always can derive type */
    if (lit_type == UNKNOWN_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    /* Pass the type */
    *type = lit_type;
    node->datatype = *type;
    return ERR_OK;
}

/*Helper function: Identifier*/
static ErrorCode identifier_expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {

    /* Looking for the variable in symtable */
    AVLnode* entry = Symtable_Search(symtl, node->data.identifier.name);
    /* Empty pointer - undefined variable */
    if (entry == NULL) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }
    /* Pointer to function - no variable with this name */
    if (symtable_is_function(entry)) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }
    /* Variable without deribed type */
    if (symtable_return_var_type(entry) == UNKNOWN_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    /* Pass the type */
    *type = symtable_return_var_type(entry);

    node->datatype = *type;
    return ERR_OK;
}

/*Helper function: Unary expression(-)*/
static ErrorCode unary_expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    data_t operand = UNKNOWN_t;
    CHECK(expr_treatment(symtl, node->data.unary_op.operand, &operand));

    if (!is_numeric(operand)) {
        return error_report(ERR_TYPE, node->line, node->column);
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
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Concatenation */
    if (node->data.binary_op.op_type == TOKEN_PLUS && left == String_t && right == String_t) {
        *type = String_t;
        node->datatype = *type;
        return ERR_OK;
    }

    /* Normal maths */
    if (is_math_or_concat_op(node->data.binary_op.op_type) && is_numeric(left) && is_numeric(right)) {
        *type = numeric_result_type(left, right);
        node->datatype = *type;
        return ERR_OK;
    }

    return error_report(ERR_TYPE, node->line, node->column);
}

/* Helper function : Binary op, relation */
static ErrorCode rel_expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    data_t left = UNKNOWN_t;
    data_t right = UNKNOWN_t;

    CHECK(expr_treatment(symtl, node->data.binary_op.operand1, &left));
    CHECK(expr_treatment(symtl, node->data.binary_op.operand2, &right));

    /* We need varaibles(expression) with derived type to compare it*/
    if (left == UNKNOWN_t || right == UNKNOWN_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Get operation type from node */
    TokenTypes op = node->data.binary_op.op_type;

    /* Introduce a variable for validation of relation operation */
    bool valid = false;

    /* Accroding to specification, we can compare numeric literals or two strings*/
    if (is_numeric(left) && is_numeric(right)) {
        valid = true;
        /* equal and not_equal operators compare only two same types
         * Important moment: chaining of relational operators is forbidden
         * that means that we forbid expressions as: Bool_type == Bool_type*/
    } else if (op == TOKEN_EQ || op == TOKEN_NEQ) {
        valid = (left == right && !(left == Bool_t || right == Bool_t));
    } else {
        /* TOKEN_LT, TOKEN_LE, TOKEN_GT, TOKEN_GE */
        valid = (left == String_t && right == String_t);
    }

    /* In the last cases it is a mistake */
    if (!valid) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    node->datatype = Bool_t;
    *type = Bool_t;
    return ERR_OK;
}

/* Post-Order expression treatment */
static ErrorCode expr_treatment(Symtable* symtl, ASTNode* node, data_t* type) {
    if (node == NULL || type == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    *type = UNKNOWN_t;

    /* If binary operation */
    if (node->type == AST_BINARY_OP) {
        /* Get operaion type*/
        TokenTypes op = node->data.binary_op.op_type;
        /* If exopression don't contain relation operators */
        if (is_math_or_concat_op(op)) {
            return binary_expr_treatment(symtl, node, type);
        } else if (is_relational_op(op)) {
            /* If exopression contain relation operators */
            return rel_expr_treatment(symtl, node, type);
        }
        return error_report(ERR_TYPE, node->line, node->column);
    }
    /* Only one unary operator - unary minus */
    if (node->type == AST_UNARY_OP) {
        return unary_expr_treatment(symtl, node, type);
        /* Literals */
    } else if (node->type == AST_LITERAL) {
        return literal_expr_treatment(node, type);
        /* Variables */
    } else if (node->type == AST_IDENTIFIER) {
        return identifier_expr_treatment(symtl, node, type);
        /* Function call */
    } else if (node->type == AST_CALL) {
        return call_treatment(symtl, node, type);
    }
    if (node->type == AST_UNIT) {
        *type = Unit_t;
        node->datatype = Unit_t;
        return ERR_OK;
    }

    return error_report(ERR_TYPE, node->line, node->column);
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

static ErrorCode assign_treatment(Symtable* symtbl, ASTNode* node) {

    AVLnode* var_node;
    var_node = Symtable_Search(symtbl, node->data.assign.name);

    /* If not found - assignment to undefined variable*/
    if (var_node == NULL || symtable_is_function(var_node)) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }

    /* variable can't be modified */
    if (symtable_is_constant(var_node)) {
        return error_report(ERR_READONLY_WRITE, node->line, node->column);
    }

    data_t init_type = UNKNOWN_t;
    CHECK(expr_treatment(symtbl, node->data.assign.body, &init_type));

    /* If we do x = Unit or can't recognize type of assign body */
    if (init_type == UNKNOWN_t || init_type == Unit_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* If we do assign with different types */
    if (symtable_return_var_type(var_node) != init_type) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    return ERR_OK;
}

static ErrorCode insert_variable(Symtable* symtbl, ASTNode* current_stmt) {
    /* Create Symtable object */
    SymbolData symdata = symtable_create_symdata_param(current_stmt->datatype, current_stmt->data.var_decl.is_const);

    /* if insert is unsuccess for some reason */
    if (Symtable_Insert(symtbl, current_stmt->data.var_decl.name, symdata) == false) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    return ERR_OK;
}

static ErrorCode fun_body_check(Symtable* symtbl, ASTNode* node) {
    /* Provide call filling function for every functins */
    for (int fun_num = 0; fun_num < node->data.program.function_count; fun_num++) {
        /* if function wasn't being controlled before */
        if (node->data.program.functions[fun_num]->data.fundef.status == NON_CHECKED) {
            CHECK(fun_body_filling(symtbl, node->data.program.functions[fun_num]));
        }
    }
    return ERR_OK;
}

static ErrorCode if_treatment(Symtable* symtbl, ASTNode* node, data_t* return_type) {

    data_t init_data = UNKNOWN_t;
    CHECK(expr_treatment(symtbl, node->data.if_stmt.condition, &init_data));

    /* contidiniot must has type bool */
    if (init_data != Bool_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Both branch can have return statement or contain return type for whole function */
    data_t if_branch = UNKNOWN_t;
    data_t else_branch = UNKNOWN_t;
    /* Recursive control other branch */
    CHECK(block_symtable_filling(symtbl, node->data.if_stmt.then_branch, &if_branch));
    CHECK(block_symtable_filling(symtbl, node->data.if_stmt.else_branch, &else_branch));

    /* If types of both blocks are the same - return type can be either if_branch or else_branch */
    if (if_branch == else_branch) {
        *return_type = if_branch;

        /* But in case
         * def foo(): Int =
         *  if( condition ) then
         *    return 1
         *  else
         *  ()
         * type can't be derived
         * */
    } else {
        *return_type = Unit_t;
    }

    return ERR_OK;
}

static ErrorCode call_treatment(Symtable* symtbl, ASTNode* node, data_t* return_type) {

    AVLnode* fun_node = Symtable_Search(symtbl, node->data.call.func_name);

    /* If not found or found variable*/
    if (fun_node == NULL || symtable_is_variable(fun_node)) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }

    /* Type wasn't indicated, that means, that we need to derive it from function body */
    if (symtable_fun_return_type(fun_node) == UNKNOWN_t) {
        CHECK(derive_funcall_type(node, fun_node, symtbl, return_type));
    }
    /* If number of arguments don't equal number of parameters */
    if (symtable_return_fun_param_num(fun_node) != node->data.call.arg_count) {
        return error_report(ERR_CALL_ARGS, node->line, node->column);
    }

    /* For each function argument control parameter type */
    for (int param_num = 0; param_num < symtable_return_fun_param_num(fun_node); param_num++) {

        /* Get type of argument*/
        data_t arg_type = UNKNOWN_t;
        CHECK(expr_treatment(symtbl, node->data.call.args[param_num], &arg_type));

        /* Compare types */
        if (arg_type != symtable_return_param_type(fun_node, param_num) &&
            /* Type needn't exactly match - any type is allowed */
            symtable_return_param_type(fun_node, param_num) != UNKNOWN_t) {
            return error_report(ERR_CALL_ARGS, node->line, node->column);
        }
    }

    /* Pass return type */
    *return_type = symtable_fun_return_type(fun_node);

    return ERR_OK;
}

static ErrorCode while_treatment(Symtable* symtbl, ASTNode* node) {

    data_t init_data = UNKNOWN_t;
    CHECK(expr_treatment(symtbl, node->data.while_stmt.condition, &init_data));

    /* contidiniot must has type bool */
    if (init_data != Bool_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Recursive control other branch */
    CHECK(block_symtable_filling(symtbl, node->data.while_stmt.body, &init_data));

    return ERR_OK;
}

static ErrorCode return_treatment(Symtable* symtbl, ASTNode* node, data_t expected_return_type) {

    data_t function_return_type = UNKNOWN_t;
    /* If function node with return is null - return Unit*/
    if (node->data.return_stmt.expr == NULL) {
        /* If return is empty - function return type must be Unit */
        if (expected_return_type != Unit_t) {
            return error_report(ERR_TYPE, node->line, node->column);
        }
        return ERR_OK;
    }
    if (node->data.return_stmt.expr->type == AST_CALL) {
        CHECK(call_treatment(symtbl, node->data.return_stmt.expr, &function_return_type));
    } else {
        CHECK(expr_treatment(symtbl, node->data.return_stmt.expr, &function_return_type));
    }
    /* Without extension we don't have Bool type*/
    if (function_return_type != expected_return_type || function_return_type == Bool_t) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    return ERR_OK;
}

static ErrorCode insert_builtin_functions(Symtable* symtbl) {

    for (int i = 0; i < NUM_OF_BUILTIN_FUN; i++) {
        SymbolData symdata;
        builtin_fun_item(&symdata, function[i]);
        /*(char*) because origin type is const */
        if (Symtable_Insert(symtbl, (char*)function[i].name, symdata) == false) {
            return error_report(ERR_INTERNAL, NO_POS, NO_POS);
        }
    }
    return ERR_OK;
}

static ErrorCode builtin_fun_item(SymbolData* sym_data, BuiltinFuncion function) {

    /* Pass all built-in function attributes to symdata item */
    sym_data->type = Function_T;
    sym_data->info.func.param_count = function.param_count;
    for (int param_num = 0; param_num < function.param_count; param_num++) {
        sym_data->info.func.param_list[param_num] = function.params_type[param_num];
    }
    sym_data->info.func.return_type = function.return_type;

    return ERR_OK;
}

static ErrorCode param_add(ASTNode* node, SymbolData* symdata) {

    data_t param_array[node->data.fundef.param_count];
    for (int i = 0; i < node->data.fundef.param_count; i++) {
        param_array[i] = node->data.fundef.params[i]->datatype;
    }
    *symdata = create_symdata_fun(node->data.fundef.param_count, node->datatype, param_array);
    return ERR_OK;
}

static ErrorCode derive_funcall_type(ASTNode* node, AVLnode* fun_node, Symtable* symtbl, data_t* return_type) {

    ASTNode* find_function = find_ast_function(program_node, fun_node->key);
    if (find_function == NULL) {
        return error_report(ERR_INTERNAL, node->line, node->column);
    }

    /* A circular dependency arises
     * The function calls itself and tries to determine its own type. Example:
     * def foo() =
     *  foo()
     */
    if (find_function->data.fundef.status == PROGRESS) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* fun_body_filling changes current_return_type to type of called function
     * Save type of caller function and put it back after check */
    data_t tmp_type_saver = current_return_type;
    CHECK(fun_body_filling(symtbl, find_function));
    current_return_type = tmp_type_saver;

    return ERR_OK;
}
