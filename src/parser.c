/**
 * @file parser.c
 * @brief Implementation of the syntax analyzer (Parser) for the IFJ26 language.
 * @details This module handles the syntax analysis using recursive descent
 *          for control structures and the mandatory program prologue.
 *
 * @author Daniil Bulgar <MER0WN>
 * @date 2026-10-31
 */

#include "parser.h"
#include "ast.h"
#include "bottom-up-parse.h"
#include "error.h"
#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief The current token being processed, received from the lexical analyzer.
 */
static Token current_token;

/**
 * @brief Pointer to the scanner instance.
 */
static Scanner* current_scanner = NULL;

/**
 * @brief Flag to track if the @main annotation has already been encountered.
 */
static bool main_declared = false;

/* Forward declarations for recursive descent functions */
static ErrorCode parse_arg(ASTNode* node);
static ErrorCode parse_arg_more(ASTNode* node);
static ErrorCode parse_if(ASTNode** node);
static ErrorCode parse_while(ASTNode** node);
static ErrorCode parse_block(ASTNode** node);
static ErrorCode parse_command(ASTNode* node);
static ErrorCode parse_command_more(ASTNode* node);
static ErrorCode parse_other(ASTNode** node);
static ErrorCode parse_other_more(ASTNode* node);
static ErrorCode parse_funcs(ASTNode* node);
static ErrorCode parse_fundef(ASTNode** node);
static ErrorCode parse_main(ASTNode *node);
static ErrorCode parse_param_list(ASTNode** node);
static ErrorCode parse_param_more(ASTNode* node);
static ErrorCode parse_type(void);
static ErrorCode parse_opt_type(ASTNode* node);
static ErrorCode parse_funbody(ASTNode** node);
static ErrorCode parse_value(ASTNode** node);
static data_t token_to_ast_type_convert(Token* token);
static ErrorCode param_node(ASTNode* node);
static ErrorCode arg_node(ASTNode* node);

/**
 * @brief Requests the next token from the lexical analyzer (scanner).
 * @details Advances the syntax analyzer by one token in the input stream.
 */
static ErrorCode advance(void) {
    if (current_scanner == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    return get_next_token(&current_token, current_scanner);
}

/**
 * @brief Checks if the current token matches the expected identifier.
 * @details If the current token is an identifier (`TOKEN_ID`) and its name
 *          matches the given @p id, it advances to the next token.
 *
 * @param[in] id The expected identifier name (e.g., "ifj26").
 *
 * @note Returns ErrorCode upon mismatch.
 */
static ErrorCode expect_id(const char* id) {
    if (current_token.type == TOKEN_ID && strcmp(current_token.buffer, id) == 0) {
        return advance();
    } else {
        return error_report(ERR_SYNTAX, current_token.line, current_token.column);
    }
}

/**
 * @brief Checks if the type of the current token matches the expected type.
 * @details If the `current_token.type` matches @p type, it advances
 *          to the next token using advance().
 *
 * @param[in] type The expected token type from TokenTypes (e.g., TOKEN_IMPORT, TOKEN_MUL).
 *                 Keywords have their own token types, so they are checked here too.
 *
 * @note Returns ErrorCode upon mismatch.
 */
static ErrorCode expect_token(TokenTypes type) {
    if (current_token.type == type) {
        return advance();
    } else {
        return error_report(ERR_SYNTAX, current_token.line, current_token.column);
    }
}

/**
 * @brief Parses function call arguments.
 * @details Grammar: ARG :: TERM ARG_MORE | e
 */
static ErrorCode parse_arg(ASTNode* node) {
    if (current_token.type == TOKEN_ID || current_token.type == TOKEN_INT_NUMBER ||
        current_token.type == TOKEN_DOUBLE_NUMBER || current_token.type == TOKEN_STRING_LITERAL) {
        CHECK(arg_node(node));
    }
    // Else: epsilon
    return ERR_OK;
}

/**
 * @brief Parses subsequent function arguments separated by commas.
 * @details Grammar: ARG_MORE :: , ARG | e
 */
static ErrorCode parse_arg_more(ASTNode* node) {
    if (current_token.type == TOKEN_COMMA) {
        CHECK(advance());
        if (current_token.type == TOKEN_ID || current_token.type == TOKEN_INT_NUMBER ||
            current_token.type == TOKEN_DOUBLE_NUMBER || current_token.type == TOKEN_STRING_LITERAL) {
            CHECK(arg_node(node));
        } else {
            return error_report(ERR_SYNTAX, current_token.line, current_token.column);
        }
    }
    // Else: epsilon
    return ERR_OK;
}

static ErrorCode parse_param_more(ASTNode* node) {
    if (current_token.type == TOKEN_COMMA) {
        CHECK(advance());
        if (current_token.type == TOKEN_ID) {
            CHECK(param_node(node));
        } else {
            return error_report(ERR_SYNTAX, current_token.line, current_token.column);
        }
    }
    // Else: epsilon
    return ERR_OK;
}

/**
 * @brief Performs syntax analysis of the mandatory IFJ26 program prologue.
 * @details Expects a strictly defined token sequence:
 *          `import ifj26.*`
 *          Generates a syntax error if any deviation is found.
 */
static ErrorCode parse_prologue(void) {
    CHECK(expect_token(TOKEN_IMPORT));
    CHECK(expect_id("ifj26"));
    CHECK(expect_token(TOKEN_DOT));
    CHECK(expect_token(TOKEN_MUL));
    CHECK(expect_token(TOKEN_EOL));

    return ERR_OK;
}

/**
 * @brief Parses an optional @main annotation and ensures uniqueness.
 * @details Grammar: MAIN :: @main OPT_EOL | e
 */
static ErrorCode parse_main(ASTNode *node) {
    if (current_token.type == TOKEN_MAIN) {
        // Set main flag for this function
        set_main_flag(node);
        // Check if a main function has already been defined in the program
        if (main_declared) {
            // Error: Multiple @main entry points are not allowed
            return error_report(ERR_REDEFINITION, current_token.line, current_token.column);
            // or ERR_SEM, not sure yet
        }

        main_declared = true;
        CHECK(advance());

        // Optional EOL after @main
        if (current_token.type == TOKEN_EOL) {
            CHECK(advance());
        }
    }
    return ERR_OK;
}

/**
 * @brief Parses an if-then-else control structure.
 * @details Grammar: IF_CON :: if expression then BLOCK else BLOCK
 */
static ErrorCode parse_if(ASTNode** node) {
    /* Create AST node for if conditionals*/
    ASTNode* if_node = ast_create_node(AST_IF, current_token.line, current_token.column);
    CHECK_NULL(if_node);
    CHECK(expect_token(TOKEN_IF));
    /* Fill subtree with condition node */
    CHECK(parse_value(&if_node->data.if_stmt.condition));
    CHECK(expect_token(TOKEN_THEN));
    /* Fill subtree with then node */
    CHECK(parse_block(&if_node->data.if_stmt.then_branch));
    CHECK(expect_token(TOKEN_ELSE));
    /* Fill subtree with else node */
    CHECK(parse_block(&if_node->data.if_stmt.else_branch));
    /* Pass a pointer */
    *node = if_node;
    return ERR_OK;
}
/**
 * @brief Parses a while loop control structure.
 * @details Grammar: WHILE :: while expression do BLOCK
 */
static ErrorCode parse_while(ASTNode** node) {
    /* Create AST node for while cyclus*/
    ASTNode* while_node = ast_create_node(AST_WHILE, current_token.line, current_token.column);
    CHECK_NULL(while_node);
    CHECK(expect_token(TOKEN_WHILE));
    /* Fill subtree with condition node */
    CHECK(parse_value(&while_node->data.while_stmt.condition));
    CHECK(expect_token(TOKEN_DO));
    /* Fill subtree with body node */
    CHECK(parse_block(&while_node->data.while_stmt.body));
    /* Pass a pointer */
    *node = while_node;

    return ERR_OK;
}

static ErrorCode parse_fundef(ASTNode** node) {

    /* Create fundef AST node */
    ASTNode* fundef = ast_create_node(AST_FUNDEF, current_token.line, current_token.column);
    CHECK_NULL(fundef);

    CHECK(parse_main(fundef));
    CHECK(expect_token(TOKEN_DEF));
    /* Name of function(pass a pointer to token buffer)*/
    fundef->data.fundef.name = strdup(current_token.buffer);
    CHECK(expect_token(TOKEN_ID)); // Function name
    CHECK(expect_token(TOKEN_LPAREN));
    CHECK(parse_param_list(&fundef));
    CHECK(expect_token(TOKEN_RPAREN));
    /* When type is optional - stay unknown
     * in other cases - change by parse_opt_type*/
    fundef->datatype = UNKNOWN_t;
    CHECK(parse_opt_type(fundef));
    CHECK(expect_token(TOKEN_ASSIGN)); // '='
    CHECK(parse_funbody(&fundef->data.fundef.body));

    *node = fundef;

    return ERR_OK;
}

/**
 * @brief Parses function parameters.
 * @details Grammar: PARAM :: e | id : TYPE PARAM_MORE
 */
static ErrorCode parse_param_list(ASTNode** node) {
    if (current_token.type == TOKEN_ID) {
        CHECK(param_node(*node));
    }
    // Else: epsilon
    return ERR_OK;
}

/**
 * @brief Parses a block of commands.
 * @details Grammar: BLOCK :: EOL INDENT COMMAND DEDENT
 */
static ErrorCode parse_block(ASTNode** node) {
    /* Create node for blocks */
    ASTNode* block = ast_create_node(AST_BLOCK, current_token.line, current_token.column);
    CHECK_NULL(block);
    CHECK(expect_token(TOKEN_EOL));
    CHECK(expect_token(TOKEN_INDENT));
    /* Storage command and increment their count */
    CHECK(parse_command(block));
    CHECK(expect_token(TOKEN_DEDENT));

    /* Pass a pointer */
    *node = block;
    return ERR_OK;
}

/**
 * @brief Parses commands sequence.
 * @details Grammar: COMMAND :: COMMAND_LIST COMMAND_MORE
 */
static ErrorCode parse_command(ASTNode* node) {

    if (current_token.type == TOKEN_IF) {
        /* Fill command with if statement */
        ASTNode* if_statement = NULL;
        CHECK(parse_if(&if_statement));
        CHECK(ast_add_children(node, if_statement));
    } else if (current_token.type == TOKEN_WHILE) {
        /* Fill command with while statement */
        ASTNode* while_statement = NULL;
        CHECK(parse_while(&while_statement));
        CHECK(ast_add_children(node, while_statement));
    } else {
        /* Fill command with other statements */
        ASTNode* command_child = NULL;
        CHECK(parse_other(&command_child));
        CHECK(ast_add_children(node, command_child));
        CHECK(parse_other_more(node));
    }
    CHECK(parse_command_more(node));
    return ERR_OK;
}

/**
 * @brief Parses an expression or function call.
 * @details Delegates expression parsing to the bottom-up precedence analyzer (PSA).
 */
static ErrorCode parse_value(ASTNode** node) { return expression_parse(&current_token, current_scanner, node); }

static ErrorCode parse_command_more(ASTNode* node) {
    if (current_token.type != TOKEN_DEDENT && current_token.type != TOKEN_EOF) {
        CHECK(parse_command(node));
    }
    return ERR_OK;
}

static ErrorCode parse_other(ASTNode** node) {

    if (current_token.type == TOKEN_VAL || current_token.type == TOKEN_VAR) {
        /* Create node for variable declaretion */
        ASTNode* var = ast_create_node(AST_VAR, current_token.line, current_token.column);
        CHECK_NULL(var);
        CHECK(advance()); // val / var
        /* Pass name of var */
        var->data.var_decl.name = strdup(current_token.buffer);
        CHECK(expect_token(TOKEN_ID));
        /* Fill it with a type of varible(or don't) */
        CHECK(parse_opt_type(var));
        CHECK(expect_token(TOKEN_ASSIGN));
        /* Fill it with value of variable */
        CHECK(parse_value(&var->data.var_decl.init_val));
        /* Pass a pointer */
        *node = var;

    } else if (current_token.type == TOKEN_RETURN) {
        /* Create node for return */
        ASTNode* return_node = ast_create_node(AST_RETURN, current_token.line, current_token.column);
        CHECK_NULL(return_node);
        CHECK(advance());
        // RET_VAL :: VALUE | e
        if (current_token.type != TOKEN_SEMICOLON && current_token.type != TOKEN_EOL) {
            /* Fill it with returning expression */
            CHECK(parse_value(&return_node->data.return_stmt.expr));
        }
        /* Pass a pointer */
        *node = return_node;
    } else if (current_token.type == TOKEN_ID) {
        /* At this moment we can't surely say what we assign(value or funcall)
         * So just save name and use it later */
        char* tmp_name_saver = strdup(current_token.buffer);
        /* Save also token position, because at the moment when we can decide with way we go
         * we read next token */
        int token_pos_saver_line = current_token.line;
        int token_pos_saver_column = current_token.column;
        CHECK(advance());
        if (current_token.type == TOKEN_ASSIGN) { // ASSIGN :: id = VALUE
            /* Create node for assign*/
            ASTNode* assign = ast_create_node(AST_ASSIGN, token_pos_saver_line, token_pos_saver_column);
            CHECK_NULL(assign);
            /* Fill it with variable name (left part of assignment) */
            assign->data.assign.name = tmp_name_saver;
            CHECK(advance());
            CHECK(parse_value(&assign->data.assign.body));
            /* Pass a pointer */
            *node = assign;
        } else if (current_token.type == TOKEN_LPAREN) { // FUNCALL
            /* Create node for assign*/
            ASTNode* funcall = ast_create_node(AST_CALL, token_pos_saver_line, token_pos_saver_column);
            CHECK_NULL(funcall);
            /* Fill it with variable name (left part of assignment) */
            funcall->data.call.func_name = tmp_name_saver;
            CHECK(advance());
            /* Fill funcall node with arguments nodes */
            CHECK(parse_arg(funcall));
            CHECK(expect_token(TOKEN_RPAREN));
            /* Pass a pointer */
            *node = funcall;
        } else {
            /* Free allocated memory if it wasn't use */
            free(tmp_name_saver);
        }
    } else {

        CHECK(parse_value(node));
    }
    return ERR_OK;
}

static ErrorCode parse_other_more(ASTNode* node) {
    if (current_token.type == TOKEN_SEMICOLON) {
        CHECK(advance());
        ASTNode* command_child_more = NULL;
        CHECK(parse_other(&command_child_more));
        CHECK(ast_add_children(node, command_child_more));
        CHECK(parse_other_more(node));
    } else {
        CHECK(expect_token(TOKEN_EOL));
    }
    return ERR_OK;
}

/**
 * @brief Parses the body of a function.
 * @details Grammar: FUNBODY :: VALUE EOL | EOL BLOCK
 */
static ErrorCode parse_funbody(ASTNode** node) {
    if (current_token.type == TOKEN_EOL) {
        CHECK(parse_block(node));
    } else {
        CHECK(parse_value(node));
        CHECK(expect_token(TOKEN_EOL));
    }
    return ERR_OK;
}

/**
 * @brief Parses supported data types.
 * @details Grammar: TYPE :: Unit | Int | Double | String
 */
static ErrorCode parse_type(void) {
    if (current_token.type == TOKEN_UNIT || current_token.type == TOKEN_INT || current_token.type == TOKEN_DOUBLE ||
        current_token.type == TOKEN_STRING) {
        CHECK(advance());
        return ERR_OK;
    }
    return error_report(ERR_SYNTAX, current_token.line, current_token.column);
}

/**
 * @brief Parses an optional return type annotation.
 * @details Grammar: OPT_TYPE :: : TYPE | e
 */
static ErrorCode parse_opt_type(ASTNode* node) {
    if (current_token.type == TOKEN_COLON) {
        CHECK(advance());
        /* Type convertation */
        node->datatype = token_to_ast_type_convert(&current_token);
        CHECK(parse_type());
    }
    // Else: epsilon (type inferred)
    return ERR_OK;
}

/**
 * @brief Parses the list of function definitions.
 * @details Grammar: FUNCS :: FUNDEF FUNCS | e
 */
static ErrorCode parse_funcs(ASTNode* node) {
    // Skip EOLs
    while (current_token.type == TOKEN_EOL) {
        CHECK(advance());
    }
    // Check if the next token starts a function definition (@main or def)
    if (current_token.type == TOKEN_MAIN || current_token.type == TOKEN_DEF) {
        ASTNode* funcs_child = NULL;
        CHECK(parse_fundef(&funcs_child));
        CHECK(ast_add_children(node, funcs_child));
        CHECK(parse_funcs(node));
    }
    // Else: epsilon (end of function list)
    return ERR_OK;
}

/**
 * @brief Entry point for the syntax analysis of the entire program.
 * @param[in,out] scanner Pointer to the initialized lexical analyzer;
 */
ErrorCode parse_program(Scanner* scanner, ASTNode** node) {
    if (scanner == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    current_scanner = scanner;

    /* Create node for program */
    ASTNode* program = ast_create_node(AST_PROGRAM, current_token.line, current_token.column);
    CHECK_NULL(program);
    CHECK(advance());
    CHECK(parse_prologue());
    /* Storage function nodes and incerement their count */
    CHECK(parse_funcs(program));

    // Skip EOLs after functions
    while (current_token.type == TOKEN_EOL) {
        CHECK(advance());
    }

    CHECK(expect_token(TOKEN_EOF));

    // After parsing the whole file, ensure that @main was actually declared
    if (!main_declared) {
        return error_report(ERR_UNDEFINED, current_token.line, current_token.column);
    }

    *node = program;

    return ERR_OK;
}

static data_t token_to_ast_type_convert(Token* token) {
    switch (token->type) {
    case (TOKEN_INT):
        return Int_t;
        break;
    case (TOKEN_STRING):
        return String_t;
        break;
    case (TOKEN_DOUBLE):
        return Double_t;
        break;
    case (TOKEN_UNIT):
        return Unit_t;
        break;
    default:
        return UNKNOWN_t;
        break;
    }
}

static ErrorCode param_node(ASTNode* node) {
    /* Create leaf with precedence SA function
     * It was create for identificators and literals, but also can be used only for idents */
    ASTNode* param_leaf = ast_psa_leaf(&current_token);
    CHECK_NULL(param_leaf);
    CHECK(advance());
    CHECK(expect_token(TOKEN_COLON));
    /* Pass a data type, data type created for AST are different, so firstly convert */
    param_leaf->datatype = token_to_ast_type_convert(&current_token);
    CHECK(ast_add_children(node, param_leaf));
    CHECK(parse_type());
    CHECK(parse_param_more(node));
    return ERR_OK;
}

static ErrorCode arg_node(ASTNode* node) {
    /* Create leaf for function arguments
     * ast_psa_leaf return node type AST_IDENTIFIER or AST_LITERAL */
    ASTNode* arg_leaf = ast_psa_leaf(&current_token);
    CHECK_NULL(arg_leaf);
    CHECK(advance());
    CHECK(ast_add_children(node, arg_leaf));
    CHECK(parse_arg_more(node));
    return ERR_OK;
};
