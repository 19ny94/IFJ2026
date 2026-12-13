/**
 * @file semantic.c
 * @brief Implementation of semantic actions
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @author Yehor Sydorenko <xsydory00@stud.fit.vut.cz> (co-author)
 * @date 2026-11-18
 */
#include "semantic.h"
#include "ast.h"
#include "error.h"
#include "parser.h"
#include "symtable.h"

/** Number of IFJ26 built-in functions */
#define NUM_OF_BUILTIN_FUN 10

/** Marks a symbol as constant (read-only) when it is inserted into symtable */
#define CONSTANT true

/**
 * @brief Scope type for redefinition check
 */
typedef enum {
    SCOPE_GLOBAL, ///< search in the whole symtable
    SCOPE_LOCAL,  ///< search in the current scope only
} ScopeType;

/* AI use:
 * AI suggested to use enum to choose which child of parent node must be converted,
 * because binary operation and function call have more than one child
 * Used prompt: «How can I tell type_casting_node which operand or argument
 *               must be converted, can it be done with enum?» */
/**
 * @brief Target of Int->Double conversion
 * @details Each value specifies which subtree of the parent node must be converted
 */
typedef enum {
    CONVERT_CHILD,         ///< the only child: init_val, assign body, return expr, fundef body
    CONVERT_LEFT_OPERAND,  ///< operand1 of binary operation
    CONVERT_RIGHT_OPERAND, ///< operand2 of binary operation
} ConvertTarget;

static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode* node);
static ErrorCode main_fun_treatment(ASTNode* node);
static ErrorCode block_symtable_filling(Symtable* symtbl, ASTNode* node, DataType* return_type);
static bool is_numeric(DataType type);
static ErrorCode expr_treatment(Symtable* symtl, ASTNode* node, DataType* type);
static DataType token_to_symtable_type_convert(TokenTypes token);
static ErrorCode insert_variable(Symtable* symtbl, ASTNode* current_stmt);
static ErrorCode var_decl_treatment(Symtable* symtbl, ASTNode* node);
static ErrorCode assign_treatment(Symtable* symtbl, ASTNode* node);
static ErrorCode fun_body_check(Symtable* symtbl, ASTNode* node);
static ErrorCode if_treatment(Symtable* symtbl, ASTNode* node, DataType* return_type);
static ErrorCode call_treatment(Symtable* symtbl, ASTNode* node, DataType* return_type);
static ErrorCode while_treatment(Symtable* symtbl, ASTNode* node);
static ErrorCode return_treatment(Symtable* symtbl, ASTNode* node);
static ErrorCode insert_builtin_functions(Symtable* symtbl);
static ErrorCode param_add(ASTNode* node, SymbolData* symdata);
static ErrorCode derive_funcall_type(ASTNode* node, AVLnode* fun_node, Symtable* symtbl);
static ErrorCode set_expr_type(ASTNode* node, DataType* type, DataType value);
static ErrorCode redefinition_check(Symtable* symtbl, char* key, ScopeType scope);
static ErrorCode type_casting_node(ASTNode* node, int child_index);

// clang-format off

/* AI use:
 * AI was used to start this structure.
 * Used prompt: «Show how to declare and initialize an array of structures (table of built-in functions),
 *               do it abstractly, so that this might serve as advice»
 *
 *              «How to handle the Any parameter type of print/toStr in call_treatment?» */

/** Table of IFJ26 built-in functions inserted into symtable before the first pass */
static const BuiltinFuncion function[] = {
    /* Print exactly one value
     * UNKNOWN_TYPE because it can get any type as a parameter*/
    {"print",      1, {UNKNOWN_TYPE},              UNIT_TYPE},
    {"readLine",   0, {0},                      STRING_TYPE},
    {"readInt",    0, {0},                      INT_TYPE},
    {"readDouble", 0, {0},                      DOUBLE_TYPE},
    {"toStr",      1, {UNKNOWN_TYPE},              STRING_TYPE},
    {"toInt",      1, {DOUBLE_TYPE},               INT_TYPE},
    {"strLength",  1, {STRING_TYPE},               INT_TYPE},
    {"subStr",     3, {STRING_TYPE, INT_TYPE, INT_TYPE}, STRING_TYPE},
    {"ord",        2, {STRING_TYPE, INT_TYPE},        INT_TYPE},
    {"chr",        1, {INT_TYPE},                  STRING_TYPE}

};
// clang-format on

/* AI use:
 * AI proposed to create a global variable to store the current function return type to compare
 * Used prompt: «What should be the third argument of return_treatment — how to get the return type of the current
 * function?»
 *
 * static here for two reasons:
 * 1. prevention of "multiple definition" error
 * 2. it is obvious who changes and works with them */
/** Return type of the function whose body is being checked */
static DataType current_return_type;
/**
 * @brief Root node of the program (AST_PROGRAM)
 * @details Set once in semantic_action, before both passes.
 *          Used to find function definition by name, when a function without
 *          declared return type is called before its body was checked
 */
static ASTNode* program_node;
/** Unique id for the next created scope */
static int next_scope_id = 1;
/** Id of the scope that is being checked */
static int current_scope_id = 0;
static bool is_math_or_concat_op(TokenTypes op);
static bool is_relational_op(TokenTypes op);

ErrorCode semantic_action(ASTNode* node) {
    /* Pass a pointer, which points to the program node */
    program_node = node;
    next_scope_id = 1;
    current_scope_id = 0;
    /* Create and init symtable structure */
    Symtable symtbl;
    symtable_init(&symtbl);
    /* Insert all built-in functions */
    CHECK(insert_builtin_functions(&symtbl));
    /* First passing */
    CHECK(fun_symtable_filling(&symtbl, node));
    /* Second passing */
    CHECK(fun_body_check(&symtbl, node));
    /* Free symtable structure */
    symtable_free(&symtbl);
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
 *  @param symtbl - Symtable structure
 *  @param node - ASTNode structure
 *  @return ERR_OK - if success
 *          ERR_INTERNAL - internal error
 *          ERR_REDEFINITION - insert a function that is already present in the table
 */
static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode* node) {

    if (node->type == AST_PROGRAM) {
        /* Fill symtable with functions from AST */
        for (int fun_num = 0; fun_num < node->data.program.function_count; fun_num++) {
            ASTNode* current_fun = node->data.program.functions[fun_num];
            /* Function redefinition check */
            CHECK(redefinition_check(symtbl, current_fun->data.fundef.name, SCOPE_GLOBAL));
            /*Create symtable item with function */
            SymbolData symdata;
            CHECK(param_add(current_fun, &symdata));
            /* if insertion is unsuccessful for some reason */
            if (symtable_insert(symtbl, current_fun->data.fundef.name, symdata) == false) {
                return error_report(ERR_INTERNAL, NO_POS, NO_POS);
            }
        }
    }

    return ERR_OK;
}

/**
 * @brief Check main function
 * @details According to specification, main function
 *          must have return type Unit and must not have parameters
 * @param node - AST_FUNDEF node of main function
 * @return ERR_OK - if success
 *         ERR_TYPE - wrong return type
 *         ERR_CALL_ARGS - main function has parameters
 */
static ErrorCode main_fun_treatment(ASTNode* node) {
    /* Main function according to specification must not have any arguments*/
    if (node->data.fundef.param_count != 0) {
        return error_report(ERR_CALL_ARGS, node->line, node->column);
        /* Main function according to specification must have a Unit return type*/
    } else if (node->datatype != UNIT_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    return ERR_OK;
}

/**
 * @brief Fill symtable with block content and do treatment
 * @details Depending on the ASTNode type do corresponding checks
 *
 * @param symtbl - Symtable structure
 * @param node - AST_BLOCK node
 * @param return_type - output: type of the last statement of the block
 * @return ERR_OK - if success
 *         else - in error cases
 */
static ErrorCode block_symtable_filling(Symtable* symtbl, ASTNode* node, DataType* return_type) {

    if (node != NULL && node->type == AST_BLOCK) {

        /* From Leo's feedback:
         * Every block can have its own scope
         * So function params and function body can be different scopes
         * That is also true according to Scala compiler */
        int saved_scope_id = current_scope_id;
        current_scope_id = next_scope_id++;
        symtable_enter_block(symtbl);

        /* For every statement in block*/
        for (int stmt_num = 0; stmt_num < node->data.block.stmt_count; stmt_num++) {
            ASTNode* current_stmt = node->data.block.statements[stmt_num];
            /* variable declaration */
            if (current_stmt->type == AST_VAR) {
                CHECK(var_decl_treatment(symtbl, current_stmt));
                *return_type = UNIT_TYPE;
                /* assignment */
            } else if (current_stmt->type == AST_ASSIGN) {
                CHECK(assign_treatment(symtbl, current_stmt));
                *return_type = UNIT_TYPE;
                /* if statement */
            } else if (current_stmt->type == AST_IF) {
                CHECK(if_treatment(symtbl, current_stmt, return_type));
                /* function call statement */
            } else if (current_stmt->type == AST_CALL) {
                CHECK(call_treatment(symtbl, current_stmt, return_type));
                /* while statement */
            } else if (current_stmt->type == AST_WHILE) {
                CHECK(while_treatment(symtbl, current_stmt));
                *return_type = UNIT_TYPE;
                /* return statement */
            } else if (current_stmt->type == AST_RETURN) {
                CHECK(return_treatment(symtbl, current_stmt));
                *return_type = current_return_type;
                /* For expressions in block */
            } else {
                CHECK(expr_treatment(symtbl, current_stmt, return_type));
            }
        }
        /* clean current scope */
        symtable_leave_block(symtbl);
        current_scope_id = saved_scope_id;
    }
    return ERR_OK;
}

/**
 * @brief Symtable filling with function body content
 * @details Insert function parameters to Symtable, derive function return type
 *          Depending on the function body(block, call/expr) - do corresponding controls
 * @param symtbl - Symtable structure
 * @param node    - ASTNode structure
 * @return ERR_OK - if success
 *         else - in error cases
 * */
static ErrorCode fun_body_filling(Symtable* symtbl, ASTNode* node) {

    /* NULL and type pointer controls */
    if (node != NULL && node->type == AST_FUNDEF) {

        int saved_scope_id = current_scope_id;
        current_scope_id = next_scope_id++;

        /* Create scope for parameters of function */
        symtable_enter_block(symtbl);

        /* Function status is PROGRESS */
        node->data.fundef.status = PROGRESS;

        /* For each parameter in function */
        for (int param_num = 0; param_num < node->data.fundef.param_count; param_num++) {
            ASTNode* current_param = node->data.fundef.params[param_num];

            /* Null pointer control */
            if (current_param == NULL) {
                return error_report(ERR_INTERNAL, node->line, node->column);
            }

            /* If function was declared before */
            CHECK(redefinition_check(symtbl, current_param->data.identifier.name, SCOPE_LOCAL));
            current_param->data.identifier.scope_id = current_scope_id;
            /* Create item in symtable for every function parameter */
            SymbolData symdata = symtable_create_symdata_param(current_param->datatype, CONSTANT, current_scope_id);
            /* if insertion is unsuccessful for some reason */
            if (symtable_insert(symtbl, current_param->data.identifier.name, symdata) == false) {
                return error_report(ERR_INTERNAL, node->line, node->column);
            }
        }

        /* Pass a node type for return type control */
        current_return_type = node->datatype;
        DataType return_type = UNKNOWN_TYPE;
        /* Null pointer check */
        if (node->data.fundef.body != NULL) {
            /* Function body can be either block or call/expression(parser processes two in one fun)*/
            if (node->data.fundef.body->type == AST_BLOCK) {
                CHECK(block_symtable_filling(symtbl, node->data.fundef.body, &return_type));
                /* expr_treatment handles expression and funcalls both */
            } else {
                CHECK(expr_treatment(symtbl, node->data.fundef.body, &return_type));
            }
        }
        /* Expected Double, got Int -> convert function body.
         * Only for body that is expression or call. For block body
         * only 'return' statements are converted (in return_treatment),
         * last statement of block is not converted
         */
        if (current_return_type == DOUBLE_TYPE && return_type == INT_TYPE &&
            node->data.fundef.body->type != AST_BLOCK) {
            CHECK(type_casting_node(node, CONVERT_CHILD));
            return_type = DOUBLE_TYPE;
        }
        /* If type is known, but not same with derived from body */
        if (current_return_type != UNKNOWN_TYPE && return_type != current_return_type) {
            return error_report(ERR_TYPE, node->line, node->column);
        }
        /* If return type is unknown - we derived it */
        if (current_return_type == UNKNOWN_TYPE) {
            /* Return BOOL without extension must be forbidden */
            if (return_type == BOOL_TYPE) {
                return error_report(ERR_TYPE, node->line, node->column);
            }
            node->datatype = return_type;
            CHECK(symtable_rewrite_fun_type(symtbl, node->data.fundef.name, return_type));
        }
        /* if function is main at the same time - do main treatment */
        if (node->data.fundef.is_main == true) {
            CHECK(main_fun_treatment(node));
        }
        /* Function status is CHECKED */
        node->data.fundef.status = CHECKED;
        /* clean current scope */
        symtable_leave_block(symtbl);
        current_scope_id = saved_scope_id;
    }
    return ERR_OK;
}

/**
 * @brief Variable declaration treatment
 * @param symtbl - Symtable structure
 * @param node    - AST_VAR node
 * @return ERR_OK - if success
 *         ERR_TYPE - type can't be derived or doesn't match declared type
 *         else - error from redefinition check, expression or insertion
 */
static ErrorCode var_decl_treatment(Symtable* symtbl, ASTNode* node) {

    /* If current node is variable */
    if (node != NULL && node->type == AST_VAR) {

        /*if it was declared in current scope */
        CHECK(redefinition_check(symtbl, node->data.var_decl.name, SCOPE_LOCAL));

        /* Try to derive type from expression on right side */
        DataType init_type = UNKNOWN_TYPE;
        CHECK(expr_treatment(symtbl, node->data.var_decl.init_val, &init_type));

        /* If type is still unrecognized - that means that we can't derive it - error */
        if (init_type == UNKNOWN_TYPE) {
            return error_report(ERR_TYPE, node->line, node->column);
        }

        /* Expected double and get int -> make type casting */
        if (node->datatype == DOUBLE_TYPE && init_type == INT_TYPE) {
            CHECK(type_casting_node(node, CONVERT_CHILD));
            init_type = DOUBLE_TYPE;
        }

        /* If the variable type was specified, but expression doesn't match:
         * Attempt to assign the wrong type to a variable */
        if (node->datatype != UNKNOWN_TYPE && node->datatype != init_type) {
            return error_report(ERR_TYPE, node->line, node->column);
        }

        /* Else - we derived variable type */
        node->datatype = init_type;

        /* Create and insert variable */
        CHECK(insert_variable(symtbl, node));
    }
    return ERR_OK;
}

/**
 * @brief Check redefinition error
 * @details Redefinition check has two ways to find an object - in local or global scope.
 *          SCOPE_LOCAL  - only current scope, because a variable can shadow
 *                         a variable with the same name from an outer scope
 *          SCOPE_GLOBAL - whole symtable, used for functions, because all
 *                         functions are global and can't be shadowed
 *
 * @param symtbl - Symtable structure
 * @param key    - Object primary key
 * @param scope  - SCOPE_LOCAL or SCOPE_GLOBAL
 * @return ERR_OK           - if success
 *         ERR_REDEFINITION - redefinition of function or variable
 */
static ErrorCode redefinition_check(Symtable* symtbl, char* key, ScopeType scope) {
    /* Search global */
    if (scope == SCOPE_GLOBAL) {
        if (symtable_search(symtbl, key) != NULL) {
            return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
        }
        /* Search local */
    } else {
        if (symtable_search_current_scope(symtbl, key) != NULL) {
            return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
        }
    }
    return ERR_OK;
}

/**
 * @brief Check if type is numeric
 * @param type - data type to check
 * @return true if type is Int or Double, false otherwise
 */
static bool is_numeric(DataType type) { return type == INT_TYPE || type == DOUBLE_TYPE; }

/**
 * @brief Check if operator is relational (<, <=, >, >=, ==, !=)
 * @param op - operator token type
 * @return true if operator is relational, false otherwise
 */
static bool is_relational_op(TokenTypes op) {
    return op == TOKEN_LESS || op == TOKEN_LESS_EQUAL || op == TOKEN_GREATER || op == TOKEN_GREATER_EQUAL ||
           op == TOKEN_EQ || op == TOKEN_NEQ;
}

/**
 * @brief Check if operator is +, -, * or / (+ is also concatenation)
 * @param op - operator token type
 * @return true if operator is arithmetic, false otherwise
 */
static bool is_math_or_concat_op(TokenTypes op) {
    return op == TOKEN_PLUS || op == TOKEN_MINUS || op == TOKEN_MUL || op == TOKEN_SLASH;
}

/**
 * @brief Result type of arithmetic operation
 * @param a - type of the left operand
 * @param b - type of the right operand
 * @return DOUBLE_TYPE if any operand is Double, INT_TYPE otherwise
 */
static DataType numeric_result_type(DataType a, DataType b) {
    return (a == DOUBLE_TYPE || b == DOUBLE_TYPE) ? DOUBLE_TYPE : INT_TYPE;
}

/**
 * @brief Derive literal type
 * @param node - AST_LITERAL node
 * @param type - output: derived type
 * @return ERR_OK - if success
 *         ERR_TYPE - unknown literal type
 */
static ErrorCode literal_expr_treatment(ASTNode* node, DataType* type) {

    /* Detect the datatype */
    DataType lit_type = token_to_symtable_type_convert(node->data.literal.literal_type);
    /* We can always derive type of a literal */
    if (lit_type == UNKNOWN_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    /* Pass the type */
    CHECK(set_expr_type(node, type, lit_type));
    return ERR_OK;
}

/**
 * @brief Derive identifier type
 * @param symtl - Symtable structure
 * @param node - AST_IDENTIFIER node
 * @param type - output: derived type
 * @return ERR_OK - if success
 *         ERR_UNDEFINED - undefined variable
 *         ERR_TYPE - variable type is unknown
 */
static ErrorCode identifier_expr_treatment(Symtable* symtl, ASTNode* node, DataType* type) {

    /* Looking for the variable in symtable */
    AVLnode* entry = symtable_search(symtl, node->data.identifier.name);
    /* Empty pointer - undefined variable */
    if (entry == NULL) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }
    /* Pointer to function - no variable with this name */
    if (symtable_is_function(entry)) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }
    /* Variable without derived type */
    if (symtable_get_var_type(entry) == UNKNOWN_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    node->data.identifier.scope_id = symtable_get_var_scope_id(entry);
    /* Pass the type */
    CHECK(set_expr_type(node, type, symtable_get_var_type(entry)));
    return ERR_OK;
}

/**
 * @brief Unary expression (-) treatment
 * @param symtl - Symtable structure
 * @param node - AST_UNARY_OP node
 * @param type - output: derived type
 * @return ERR_OK - if success
 *         ERR_TYPE - operand is not numeric
 *         else - error from operand
 */
static ErrorCode unary_expr_treatment(Symtable* symtl, ASTNode* node, DataType* type) {
    DataType operand = UNKNOWN_TYPE;
    CHECK(expr_treatment(symtl, node->data.unary_op.operand, &operand));

    if (!is_numeric(operand)) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Pass the type */
    CHECK(set_expr_type(node, type, operand));
    return ERR_OK;
}

/**
 * @brief Arithmetic binary expression and concatenation treatment
 * @details Int operand is converted to Double if the other operand is Double
 * @param symtl - Symtable structure
 * @param node - AST_BINARY_OP node with +, -, * or /
 * @param type - output: derived type
 * @return ERR_OK - if success
 *         ERR_TYPE - incompatible operand types
 *         else - error from operands
 */
static ErrorCode binary_expr_treatment(Symtable* symtl, ASTNode* node, DataType* type) {
    DataType left = UNKNOWN_TYPE;
    DataType right = UNKNOWN_TYPE;

    CHECK(expr_treatment(symtl, node->data.binary_op.operand1, &left));
    CHECK(expr_treatment(symtl, node->data.binary_op.operand2, &right));

    /* If it's still unknown or Unit - invalid operand */
    if (left == UNKNOWN_TYPE || right == UNKNOWN_TYPE || left == UNIT_TYPE || right == UNIT_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    if (left == DOUBLE_TYPE && right == INT_TYPE) {
        CHECK(type_casting_node(node, CONVERT_RIGHT_OPERAND));
        right = DOUBLE_TYPE;
    } else if (right == DOUBLE_TYPE && left == INT_TYPE) {
        CHECK(type_casting_node(node, CONVERT_LEFT_OPERAND));
        left = DOUBLE_TYPE;
    }

    /* Concatenation */
    if (node->data.binary_op.op_type == TOKEN_PLUS && left == STRING_TYPE && right == STRING_TYPE) {
        /* Pass the type */
        CHECK(set_expr_type(node, type, STRING_TYPE));
        return ERR_OK;
    }

    /* Normal maths */
    if (is_numeric(left) && is_numeric(right)) {
        /* Pass the type */
        CHECK(set_expr_type(node, type, numeric_result_type(left, right)));
        return ERR_OK;
    }

    return error_report(ERR_TYPE, node->line, node->column);
}

/**
 * @brief Relational binary expression treatment
 * @details Numbers can be compared with each other, strings can be compared with
 *          relational operators, == and != compare two operands of the same type
 * @param symtl - Symtable structure
 * @param node - AST_BINARY_OP node with relational operator
 * @param type - output: derived type (Bool)
 * @return ERR_OK - if success
 *         ERR_TYPE - incompatible operand types
 *         else - error from operands
 */
static ErrorCode rel_expr_treatment(Symtable* symtl, ASTNode* node, DataType* type) {
    DataType left = UNKNOWN_TYPE;
    DataType right = UNKNOWN_TYPE;

    CHECK(expr_treatment(symtl, node->data.binary_op.operand1, &left));
    CHECK(expr_treatment(symtl, node->data.binary_op.operand2, &right));

    /* We need operands with derived type to compare them */
    if (left == UNKNOWN_TYPE || right == UNKNOWN_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    if (left == DOUBLE_TYPE && right == INT_TYPE) {
        CHECK(type_casting_node(node, CONVERT_RIGHT_OPERAND));
        right = DOUBLE_TYPE;
    } else if (left == INT_TYPE && right == DOUBLE_TYPE) {
        CHECK(type_casting_node(node, CONVERT_LEFT_OPERAND));
        left = DOUBLE_TYPE;
    }

    /* Get operation type from node */
    TokenTypes op = node->data.binary_op.op_type;

    /* Introduce a variable for validation of relation operation */
    bool valid = false;

    /* According to specification, we can compare numeric values or two strings */
    if (is_numeric(left) && is_numeric(right)) {
        valid = true;
        /* equal and not_equal operators compare only two same types
         * Important: chaining of relational operators is forbidden,
         * that means that we forbid expressions like BOOL_TYPE == BOOL_TYPE */
    } else if (op == TOKEN_EQ || op == TOKEN_NEQ) {
        /* It is enough to check either left or right */
        valid = (left == right && left != BOOL_TYPE);
    } else {
        /* TOKEN_LT, TOKEN_LE, TOKEN_GT, TOKEN_GE */
        valid = (left == STRING_TYPE && right == STRING_TYPE);
    }

    /* In all other cases it is an error */
    if (!valid) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    CHECK(set_expr_type(node, type, BOOL_TYPE));
    return ERR_OK;
}

/**
 * @brief Expression treatment (post-order)
 * @details Derives the type of the expression and checks its operands.
 *          Handles binary and unary operations, literals, identifiers,
 *          function calls and Unit
 * @param symtl - Symtable structure
 * @param node - expression node
 * @param type - output: derived type
 * @return ERR_OK - if success
 *         ERR_INTERNAL - NULL pointer
 *         else - error from subexpression
 */
static ErrorCode expr_treatment(Symtable* symtl, ASTNode* node, DataType* type) {
    if (node == NULL || type == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    *type = UNKNOWN_TYPE;

    /* If binary operation */
    if (node->type == AST_BINARY_OP) {
        /* Get operation type*/
        TokenTypes op = node->data.binary_op.op_type;
        /* If expression doesn't contain relation operators */
        if (is_math_or_concat_op(op)) {
            return binary_expr_treatment(symtl, node, type);
        } else if (is_relational_op(op)) {
            /* If expression contains relation operators */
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
        /* Pass the type */
        CHECK(set_expr_type(node, type, UNIT_TYPE));
        return ERR_OK;
    }

    return error_report(ERR_TYPE, node->line, node->column);
}

/**
 * @brief Convert literal token type to DataType
 * @param token - literal token type
 * @return corresponding DataType, UNKNOWN_TYPE for other tokens
 */
static DataType token_to_symtable_type_convert(TokenTypes token) {
    switch (token) {
    case (TOKEN_INT_NUMBER):
        return INT_TYPE;
    case (TOKEN_DOUBLE_NUMBER):
        return DOUBLE_TYPE;
    case (TOKEN_STRING_LITERAL):
        return STRING_TYPE;
    default:
        return UNKNOWN_TYPE;
    }
}

/**
 * @brief Assignment treatment
 * @details Variable must exist and must not be val. Type of the right side
 *          must match variable type (Int is converted to Double)
 * @param symtbl - Symtable structure
 * @param node - AST_ASSIGN node
 * @return ERR_OK - if success
 *         ERR_UNDEFINED - undefined variable
 *         ERR_READONLY_WRITE - assignment to val
 *         ERR_TYPE - type mismatch
 *         else - error from expression
 */
static ErrorCode assign_treatment(Symtable* symtbl, ASTNode* node) {

    AVLnode* var_node;
    /* Find the variable to which we are assigning a value */
    var_node = symtable_search(symtbl, node->data.assign.name);

    /* If not found - assignment to undefined variable*/
    if (var_node == NULL || symtable_is_function(var_node)) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }

    /* variable can't be modified */
    if (symtable_is_constant(var_node)) {
        return error_report(ERR_READONLY_WRITE, node->line, node->column);
    }

    node->data.assign.scope_id = symtable_get_var_scope_id(var_node);

    /* Derive right side of assignment */
    DataType init_type = UNKNOWN_TYPE;
    CHECK(expr_treatment(symtbl, node->data.assign.body, &init_type));

    /* Can't derive type of assign body */
    if (init_type == UNKNOWN_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Save variable type into separate variable */
    DataType variable_type = symtable_get_var_type(var_node);

    /* Expected double and get int -> make type casting */
    if (variable_type == DOUBLE_TYPE && init_type == INT_TYPE) {
        CHECK(type_casting_node(node, CONVERT_CHILD));
        init_type = DOUBLE_TYPE;
    }

    /* If types are different */
    if (variable_type != init_type) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    return ERR_OK;
}

/**
 * @brief Create symbol_variable and insert it in symtable current scope
 * @param symtbl - Symtable structure
 * @param current_stmt - AST_VAR node with derived type
 *
 * @return ERR_OK - if success
 *         ERR_INTERNAL - insert error
 */
static ErrorCode insert_variable(Symtable* symtbl, ASTNode* current_stmt) {
    current_stmt->data.var_decl.scope_id = current_scope_id;
    /* Create Symtable object */
    SymbolData symdata =
        symtable_create_symdata_param(current_stmt->datatype, current_stmt->data.var_decl.is_const, current_scope_id);

    /* if insertion is unsuccessful for some reason */
    if (symtable_insert(symtbl, current_stmt->data.var_decl.name, symdata) == false) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    return ERR_OK;
}

/**
 * @brief Second pass: check bodies of all functions
 * @param symtbl - Symtable structure
 * @param node   - AST_PROGRAM structure
 * @return ERR_OK - if success
 *         else - error from function body
 */
static ErrorCode fun_body_check(Symtable* symtbl, ASTNode* node) {
    /* Check body of every function */
    for (int fun_num = 0; fun_num < node->data.program.function_count; fun_num++) {
        /* if function wasn't checked before */
        if (node->data.program.functions[fun_num]->data.fundef.status == NON_CHECKED) {
            CHECK(fun_body_filling(symtbl, node->data.program.functions[fun_num]));
        }
    }
    return ERR_OK;
}

/**
 * @brief If statement treatment and derive its result type
 * @details Condition must be Bool. Both branches are checked as blocks.
 *          If both branches have the same type, if has this type, else Unit
 *
 * @param symtbl - Symtable structure
 * @param node - AST_IF structure
 * @param return_type - result type of if statement
 *
 * @return ERR_OK - if success
 *         ERR_TYPE - condition is not bool type
 *         else - error from condition or branches
 */
static ErrorCode if_treatment(Symtable* symtbl, ASTNode* node, DataType* return_type) {

    DataType init_data = UNKNOWN_TYPE;
    CHECK(expr_treatment(symtbl, node->data.if_stmt.condition, &init_data));

    /* condition must have type bool */
    if (init_data != BOOL_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Both branches can contain return statement or define type of the whole if */
    DataType if_branch = UNKNOWN_TYPE;
    DataType else_branch = UNKNOWN_TYPE;
    /* Recursively check both branches */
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
        *return_type = UNIT_TYPE;
    }

    return ERR_OK;
}

/**
 * @brief Call statement treatment
 * @details Called function doesn't need declared type. In this case we need to derive it:
 *          function body is checked and its return type is derived. Function is marked
 *          as CHECKED, so second pass won't check it again
 *
 * @param symtbl - Symtable structure
 * @param node - AST_CALL structure
 * @param return_type - result type of call statement
 *
 * @return ERR_OK - if success
 *         ERR_UNDEFINED - undefined function called
 *         ERR_CALL_ARGS - wrong arguments of called function
 *         ERR_TYPE - recursion without declared return type
 *         else - error from argument or function body
 */
static ErrorCode call_treatment(Symtable* symtbl, ASTNode* node, DataType* return_type) {

    AVLnode* fun_node = symtable_search(symtbl, node->data.call.func_name);

    /* If not found or found variable*/
    if (fun_node == NULL || symtable_is_variable(fun_node)) {
        return error_report(ERR_UNDEFINED, node->line, node->column);
    }

    /* Type wasn't indicated, that means that we need to derive it from function body */
    if (symtable_get_return_type(fun_node) == UNKNOWN_TYPE) {
        CHECK(derive_funcall_type(node, fun_node, symtbl));
    }
    /* If number of arguments doesn't equal number of parameters */
    if (symtable_get_fun_param_num(fun_node) != node->data.call.arg_count) {
        return error_report(ERR_CALL_ARGS, node->line, node->column);
    }

    /* For each function argument control parameter type */
    for (int param_num = 0; param_num < symtable_get_fun_param_num(fun_node); param_num++) {

        /* Get type of argument*/
        DataType arg_type = UNKNOWN_TYPE;
        CHECK(expr_treatment(symtbl, node->data.call.args[param_num], &arg_type));

        /* Compare types */
        DataType tmp_param_saver = symtable_get_param_type(fun_node, param_num);

        /* Expected double and get int -> make type casting */
        if (tmp_param_saver == DOUBLE_TYPE && arg_type == INT_TYPE) {
            /* Parameter is Double, argument is Int:
             * convert argument on param_num position */
            CHECK(type_casting_node(node, param_num));
            arg_type = DOUBLE_TYPE;
        }

        /* Type needn't exactly match - any type is allowed */
        if (arg_type != tmp_param_saver && tmp_param_saver != UNKNOWN_TYPE) {
            return error_report(ERR_CALL_ARGS, node->line, node->column);
        }
    }
    /* Pass return type */
    *return_type = symtable_get_return_type(fun_node);

    return ERR_OK;
}

/**
 * @brief While statement treatment
 * @details Condition must be Bool type
 *
 * @param symtbl - Symtable structure
 * @param node - AST_WHILE structure
 *
 * @return ERR_OK - if success
 *         ERR_TYPE - condition is not bool type
 *         else - error from condition or loop body
 */
static ErrorCode while_treatment(Symtable* symtbl, ASTNode* node) {

    DataType init_data = UNKNOWN_TYPE;
    CHECK(expr_treatment(symtbl, node->data.while_stmt.condition, &init_data));

    /* condition must have type bool */
    if (init_data != BOOL_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }

    /* Recursively check loop body */
    CHECK(block_symtable_filling(symtbl, node->data.while_stmt.body, &init_data));

    return ERR_OK;
}

/**
 * @brief Return statement treatment
 * @details Return expression must correspond to declared function type.
 *          If return expression is empty - function return type must be Unit
 *          If return type wasn't declared - error
 *          Bool type expression can't be returned
 *
 * @param symtbl - Symtable structure
 * @param node - AST_RETURN structure
 *
 * @return ERR_OK - if success
 *         ERR_TYPE - not corresponding return type
 *         else - error from return expression
 */
static ErrorCode return_treatment(Symtable* symtbl, ASTNode* node) {

    DataType function_return_type = UNKNOWN_TYPE;
    /* Empty return (without expression) */
    if (node->data.return_stmt.expr == NULL) {
        /* If return is empty - function return type must be Unit */
        if (current_return_type != UNIT_TYPE) {
            return error_report(ERR_TYPE, node->line, node->column);
        }
        return ERR_OK;
    }
    /* expr_treatment handles both expressions and function calls */
    CHECK(expr_treatment(symtbl, node->data.return_stmt.expr, &function_return_type));

    /* Expected double and get int -> make type casting */
    if (current_return_type == DOUBLE_TYPE && function_return_type == INT_TYPE) {
        CHECK(type_casting_node(node, CONVERT_CHILD));
        function_return_type = DOUBLE_TYPE;
    }

    /* Without extension we don't have Bool type*/
    if (function_return_type != current_return_type || function_return_type == BOOL_TYPE) {
        return error_report(ERR_TYPE, node->line, node->column);
    }
    return ERR_OK;
}

/**
 * @brief Insert built-in IFJ26 functions in symtable
 * @param symtbl - Symtable structure
 *
 * @return ERR_OK - if success
 *         ERR_INTERNAL - insert error
 */
static ErrorCode insert_builtin_functions(Symtable* symtbl) {

    for (int i = 0; i < NUM_OF_BUILTIN_FUN; i++) {
        SymbolData symdata = symtable_create_symdata_fun(function[i].param_count, function[i].return_type,
                                                         (DataType*)function[i].params_type);
        /*(char*) because original type is const */
        if (symtable_insert(symtbl, (char*)function[i].name, symdata) == false) {
            return error_report(ERR_INTERNAL, NO_POS, NO_POS);
        }
    }
    return ERR_OK;
}

/**
 * @brief Create symtable data of function parameters
 * @param symdata - Symdata structure(symtable object)
 * @param node   - AST_FUNDEF structure
 *
 * @return ERR_OK - if success
 */
static ErrorCode param_add(ASTNode* node, SymbolData* symdata) {

    DataType param_array[node->data.fundef.param_count];
    for (int i = 0; i < node->data.fundef.param_count; i++) {
        param_array[i] = node->data.fundef.params[i]->datatype;
    }
    *symdata = symtable_create_symdata_fun(node->data.fundef.param_count, node->datatype, param_array);
    return ERR_OK;
}

/**
 * @brief Derive return type of called function without declared type
 * @details Function has UNKNOWN_TYPE, because its body wasn't checked yet.
 *          Body is checked immediately, return type is derived and saved
 *          to symtable, function becomes CHECKED.
 *          current_return_type of caller is saved and restored around check
 * @param node     - AST_CALL node
 * @param fun_node - symtable node of called function
 * @param symtbl   - Symtable structure
 * @return ERR_OK - if success
 *         ERR_TYPE - circular dependency (recursion without declared type)
 *         ERR_INTERNAL - called function not found in AST
 *         else - error from body check of called function
 */
static ErrorCode derive_funcall_type(ASTNode* node, AVLnode* fun_node, Symtable* symtbl) {

    /* Create temporary stack structure
     * Test, which was generated by AI:
     *
     *  val secret = 1
     *  val x = later()
     *  print(x)
     *
     *  def later() = secret
     *
     *  Indicates that function "later" has access to main function scope
     *  Of course, that is not expected behaviour, so we need to separate their scopes
     *  Just creating another scope is not a working idea - "later" can still find it while going deeper in scopes
     *  The best way that I found - create temporary symtable structure
     */
    Symtable symtbl_tmp = *symtbl;
    init_stack(&symtbl_tmp.scope_stack);

    ASTNode* find_function = ast_find_function(program_node, fun_node->key);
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
    DataType tmp_type_saver = current_return_type;
    CHECK(fun_body_filling(&symtbl_tmp, find_function));
    current_return_type = tmp_type_saver;

    return ERR_OK;
}

/**
 * @brief Save derived type of expression to output pointer and ASTNode
 * @param node  - ASTNode expression structure
 * @param type  - caller output
 * @param value - derived type
 * @return ERR_OK
 */
static ErrorCode set_expr_type(ASTNode* node, DataType* type, DataType value) {
    *type = value;
    node->datatype = *type;
    return ERR_OK;
}

/**
 * @brief Insert explicit type conversion node
 * @details IFJ26 allows implicit Int->Double conversion in cases
 *          where we expect a Double but receive an Int. In such cases
 *          AST_CONVERT node is inserted between parent node and the expression.
 *          Example for identifier:
 *
 *
 *          -----                   -----
 *          | x |                   | x |
 *          -----                   -----
 *            |                       |
 *            v                       v
 *          -----                   -----
 *          | 1 |                  convert
 *          -----                   -----
 *                                    |
 *                                    v
 *                                  -----
 *                                  | 1 |
 *                                  -----
 *
 * @param node  - parent node of the expression to convert
 * @param child_index - ConvertTarget for binary operation,
 *                      argument position for AST_CALL, ignored otherwise
 * @return ERR_OK - if success
 *         ERR_INTERNAL - NULL pointer or unsupported parent node
 */
static ErrorCode type_casting_node(ASTNode* node, int child_index) {

    /* NULL pointer check */
    if (node == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    /* Create conversion node */
    ASTNode* new_conv_node = ast_create_node(AST_CONVERT, node->line, node->column);

    /* NULL pointer check */
    if (new_conv_node == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    /* Set it DOUBLE TYPE - we have only Int->Double conversion */
    new_conv_node->datatype = DOUBLE_TYPE;

    /* If ASTNode is AST_VAR*/
    if (node->type == AST_VAR) {
        /* Old expression becomes child of convert node,
         * convert node takes its place in parent */
        new_conv_node->data.convert.body = node->data.var_decl.init_val;
        node->data.var_decl.init_val = new_conv_node;

        /* If ASTNode is AST_ASSIGNMENT*/
    } else if (node->type == AST_ASSIGN) {
        new_conv_node->data.convert.body = node->data.assign.body;
        node->data.assign.body = new_conv_node;

        /* If ASTNode is AST_RETURN*/
    } else if (node->type == AST_RETURN) {
        new_conv_node->data.convert.body = node->data.return_stmt.expr;
        node->data.return_stmt.expr = new_conv_node;

        /* If ASTNode is AST_BINARY_OP*/
    } else if (node->type == AST_BINARY_OP) {
        /* Binary operation with Int and Double operands: Int operand is converted
         * 1 + 2.5 -> left operand (CONVERT_LEFT_OPERAND)
         * 2.5 + 1 -> right operand (CONVERT_RIGHT_OPERAND) */
        if (child_index == CONVERT_LEFT_OPERAND) {
            new_conv_node->data.convert.body = node->data.binary_op.operand1;
            node->data.binary_op.operand1 = new_conv_node;
        } else {
            new_conv_node->data.convert.body = node->data.binary_op.operand2;
            node->data.binary_op.operand2 = new_conv_node;
        }
        /* For AST_CALL conversion argument on corresponding position */
    } else if (node->type == AST_CALL) {
        new_conv_node->data.convert.body = node->data.call.args[child_index];
        node->data.call.args[child_index] = new_conv_node;
        /* For AST_FUNDEF in cases, when function body is call or expression */
    } else if (node->type == AST_FUNDEF) {
        new_conv_node->data.convert.body = node->data.fundef.body;
        node->data.fundef.body = new_conv_node;
    } else {
        /* Parent node can't contain converted expression */
        ast_free(new_conv_node);
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    return ERR_OK;
}
