/**
 * @file parser.c
 * @brief Implementation of the syntax analyzer (Parser) for the IFJ26 language.
 * @details This module handles the syntax analysis using recursive descent
 *          for control structures and the mandatory program prologue.
 *
 * @author Daniil Bulgar <xbulgad00@stud.fit.vut.cz>
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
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

/** @brief The current token being processed, received from the lexical analyzer. */
static Token current_token;

/** @brief Next token lookahead buffer. */
static Token next_token;

/** @brief Pointer to the scanner instance. */
static Scanner* current_scanner = NULL;

/** @brief Flag to track if the \@main annotation has already been encountered. */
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
static ErrorCode parse_main(ASTNode* node);
static ErrorCode parse_param_list(ASTNode** node);
static ErrorCode parse_param_more(ASTNode* node);
static ErrorCode parse_type(void);
static ErrorCode parse_opt_type(ASTNode* node);
static ErrorCode parse_funbody(ASTNode** node);
static ErrorCode parse_value(ASTNode** node);
static DataType token_to_ast_type_convert(Token* token);
static ErrorCode param_node(ASTNode* node);
static ErrorCode arg_node(ASTNode* node);
static ErrorCode set_as_constant(ASTNode* node);

/**
 * @brief Frees token buffer from memory
 * @param token - token pointer
 */
static void free_token_buffer(Token* token) {
    if (token != NULL && token->buffer != NULL) {
        free(token->buffer);
        token->buffer = NULL;
    }
}

/**
 * @brief Copies text of the token
 * @details Buffer of the source token is duplicated (strdup),
 *          so the destination token owns its own copy.
 * @param dst - token destination
 * @param src - token source
 * @return ERR_OK - if success
 *         ERR_INTERNAL - internal error
 */
static ErrorCode copy_token_buffer(Token* dst, const Token* src) {
    dst->buffer = NULL;
    if (src->buffer != NULL) {
        dst->buffer = strdup(src->buffer);
        if (dst->buffer == NULL) {
            return error_report(ERR_INTERNAL, NO_POS, NO_POS);
        }
    }
    return ERR_OK;
}

/**
 * @brief Initializes current_token and next_token from the scanner.
 * @return ERR_OK - if success
 *         ERR_INTERNAL - scanner isn't set or memory allocation failed
 *         else - error from scanner
 */
static ErrorCode init_tokens(void) {
    Token raw_cur = {0};
    Token raw_next = {0};

    if (current_scanner == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    CHECK(get_next_token(&raw_cur, current_scanner));
    CHECK(get_next_token(&raw_next, current_scanner));

    free_token_buffer(&current_token);
    free_token_buffer(&next_token);

    current_token = raw_cur;
    CHECK(copy_token_buffer(&current_token, &raw_cur));

    next_token = raw_next;
    CHECK(copy_token_buffer(&next_token, &raw_next));

    return ERR_OK;
}

/* Advances by one token using the 1-token lookahead buffer (documented in parser.h) */
ErrorCode advance(void) {
    Token raw_next = {0};

    if (current_scanner == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    // Fetch next token before overwriting current_token's owned buffer
    CHECK(get_next_token(&raw_next, current_scanner));

    free_token_buffer(&current_token);
    current_token = next_token;

    next_token = raw_next;
    CHECK(copy_token_buffer(&next_token, &raw_next));

    return ERR_OK;
}

/**
 * @brief Checks if the current token matches the expected identifier.
 * @details If the current token is an identifier (`TOKEN_ID`) and its name
 *          matches the given @p id, it advances to the next token.
 *
 * @param[in] id The expected identifier name (e.g., "ifj26").
 * @return ERR_OK - if success
 *         ERR_SYNTAX - token doesn't match
 *         else - error from advance()
 */
static ErrorCode expect_id(const char* id) {
    if (current_token.type == TOKEN_ID && strcmp(current_token.buffer, id) == 0) {
        return advance();
    }
    return error_report(ERR_SYNTAX, current_token.line, current_token.column);
}

/**
 * @brief Checks if the type of the current token matches the expected type.
 * @details If the `current_token.type` matches @p type, it advances
 *          to the next token using advance().
 *
 * @param[in] type The expected token type from TokenTypes (e.g., TOKEN_IMPORT, TOKEN_MUL).
 *                 Keywords have their own token types, so they are checked here too.
 * @return ERR_OK - if success
 *         ERR_SYNTAX - token doesn't match
 *         else - error from advance()
 */
static ErrorCode expect_token(TokenTypes type) {
    if (current_token.type == type) {
        return advance();
    }
    return error_report(ERR_SYNTAX, current_token.line, current_token.column);
}

/**
 * @brief Parses function call arguments.
 * @details Grammar: ARG :: TERM ARG_MORE | e
 * @param node - AST_CALL node, arguments are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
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
 *          Trailing comma before ')' is allowed.
 * @param node - AST_CALL node, arguments are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_arg_more(ASTNode* node) {
    if (current_token.type == TOKEN_COMMA) {
        CHECK(advance());
        if (current_token.type == TOKEN_ID || current_token.type == TOKEN_INT_NUMBER ||
            current_token.type == TOKEN_DOUBLE_NUMBER || current_token.type == TOKEN_STRING_LITERAL) {
            CHECK(arg_node(node));
        } else if (current_token.type == TOKEN_RPAREN && current_token.trailing_comma) {
            // Trailing comma after newline before ')': epsilon, ')' is consumed by caller
            return ERR_OK;
        } else {
            return error_report(ERR_SYNTAX, current_token.line, current_token.column);
        }
    }
    // Else: epsilon
    return ERR_OK;
}

/**
 * @brief Parses subsequent function parameters separated by commas.
 * @details Grammar: PARAM_MORE :: , PARAM | e
 *          Trailing comma before ')' is allowed.
 * @param node - AST_FUNDEF node, parameters are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_param_more(ASTNode* node) {
    if (current_token.type == TOKEN_COMMA) {
        CHECK(advance());
        if (current_token.type == TOKEN_ID) {
            CHECK(param_node(node));
        } else if (current_token.type == TOKEN_RPAREN && current_token.trailing_comma) {
            // Trailing comma after newline before ')': epsilon, ')' is consumed by caller
            return ERR_OK;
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
 *          `import ifj26.*` followed by EOL.
 *          Generates a syntax error if any deviation is found.
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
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
 * @brief Parses an optional \@main annotation and ensures uniqueness.
 * @details Grammar: MAIN :: \@main OPT_EOL | e
 * @param node - AST_FUNDEF node, main flag is set for it
 * @return ERR_OK - if success
 *         ERR_REDEFINITION - \@main is declared more than once
 *         else - error from advance()
 */
static ErrorCode parse_main(ASTNode* node) {
    if (current_token.type == TOKEN_MAIN) {
        // Set main flag for this function
        ast_set_main_flag(node);
        // Check if a main function has already been defined in the program
        if (main_declared) {
            // Error: Multiple @main entry points are not allowed
            return error_report(ERR_REDEFINITION, current_token.line, current_token.column);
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
 * @param[out] node - created AST_IF node
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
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
 * @param[out] node - created AST_WHILE node
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_while(ASTNode** node) {
    /* Create AST node for while loop */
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

/**
 * @brief Parses a function definition.
 * @details Grammar: FUNDEF :: MAIN def id ( PARAM ) OPT_TYPE = FUNBODY
 * @param[out] node - created AST_FUNDEF node
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_fundef(ASTNode** node) {

    /* Create fundef AST node */
    ASTNode* fundef = ast_create_node(AST_FUNDEF, current_token.line, current_token.column);
    CHECK_NULL(fundef);

    CHECK(parse_main(fundef));
    CHECK(expect_token(TOKEN_DEF));
    /* Name of function (copy of token buffer) */
    fundef->data.fundef.name = strdup(current_token.buffer);
    CHECK(expect_token(TOKEN_ID)); // Function name
    CHECK(expect_token(TOKEN_LPAREN));
    CHECK(parse_param_list(&fundef));
    CHECK(expect_token(TOKEN_RPAREN));
    /* When type is optional - stay unknown
     * in other cases - change by parse_opt_type*/
    fundef->datatype = UNKNOWN_TYPE;
    CHECK(parse_opt_type(fundef));
    CHECK(expect_token(TOKEN_ASSIGN)); // '='
    CHECK(parse_funbody(&fundef->data.fundef.body));

    *node = fundef;

    return ERR_OK;
}

/**
 * @brief Parses function parameters.
 * @details Grammar: PARAM :: e | id : TYPE PARAM_MORE
 * @param node - pointer to AST_FUNDEF node, parameters are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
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
 * @param[out] node - created AST_BLOCK node
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_block(ASTNode** node) {
    /* Create node for blocks */
    ASTNode* block = ast_create_node(AST_BLOCK, current_token.line, current_token.column);
    CHECK_NULL(block);
    CHECK(expect_token(TOKEN_EOL));
    CHECK(expect_token(TOKEN_INDENT));
    /* Store commands and increment their count */
    CHECK(parse_command(block));
    CHECK(expect_token(TOKEN_DEDENT));

    /* Pass a pointer */
    *node = block;
    return ERR_OK;
}

/**
 * @brief Parses commands sequence.
 * @details Grammar: COMMAND :: COMMAND_LIST COMMAND_MORE
 * @param node - AST_BLOCK node, commands are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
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
        if (command_child != NULL) {
            CHECK(ast_add_children(node, command_child));
        }
        CHECK(parse_other_more(node));
    }
    CHECK(parse_command_more(node));
    return ERR_OK;
}

/**
 * @brief Parses an expression or function call.
 * @details Function call (id followed by '(') is parsed here,
 *          other expressions are delegated to the bottom-up precedence analyzer (PSA).
 * @param[out] node - created AST_CALL node or expression subtree
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_value(ASTNode** node) {
    // Function call starts with ID followed by '('
    if (current_token.type == TOKEN_ID && next_token.type == TOKEN_LPAREN) {
        ASTNode* funcall = ast_create_node(AST_CALL, current_token.line, current_token.column);
        CHECK_NULL(funcall);
        funcall->data.call.func_name = strdup(current_token.buffer);
        CHECK_NULL(funcall->data.call.func_name);
        CHECK(advance()); // consume ID
        CHECK(advance()); // consume '('
        CHECK(parse_arg(funcall));
        CHECK(expect_token(TOKEN_RPAREN));
        *node = funcall;
        return ERR_OK;
    }
    // Otherwise delegate expression to PSA and refresh lookahead token
    CHECK(expression_parse(&current_token, node));
    return ERR_OK;
}

/**
 * @brief Parses the rest of the commands in a block.
 * @details Grammar: COMMAND_MORE :: COMMAND | e
 *          Ends on DEDENT or EOF.
 * @param node - AST_BLOCK node, commands are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_command_more(ASTNode* node) {
    if (current_token.type != TOKEN_DEDENT && current_token.type != TOKEN_EOF) {
        CHECK(parse_command(node));
    }
    return ERR_OK;
}

/**
 * @brief Parses non-control statements: declarations, assignments, return, calls, expressions or empty EOL.
 * @param[out] node - created statement node, NULL for empty line
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_other(ASTNode** node) {
    *node = NULL;

    // Empty line inside a block: handled as empty command, EOL is consumed by parse_other_more
    if (current_token.type == TOKEN_EOL) {
        return ERR_OK;
    }

    if (current_token.type == TOKEN_VAL || current_token.type == TOKEN_VAR) {
        ASTNode* var = ast_create_node(AST_VAR, current_token.line, current_token.column);
        /* If type is TOKEN_VAL - declared variable is constant */
        if (current_token.type == TOKEN_VAL) {
            CHECK(set_as_constant(var));
        }
        CHECK_NULL(var);
        CHECK(advance());
        var->data.var_decl.name = strdup(current_token.buffer);
        CHECK_NULL(var->data.var_decl.name);
        CHECK(expect_token(TOKEN_ID));
        CHECK(parse_opt_type(var));
        CHECK(expect_token(TOKEN_ASSIGN));
        CHECK(parse_value(&var->data.var_decl.init_val));
        *node = var;
    } else if (current_token.type == TOKEN_RETURN) {
        ASTNode* return_node = ast_create_node(AST_RETURN, current_token.line, current_token.column);
        CHECK_NULL(return_node);
        CHECK(advance());
        if (current_token.type != TOKEN_SEMICOLON && current_token.type != TOKEN_EOL) {
            CHECK(parse_value(&return_node->data.return_stmt.expr));
        }
        *node = return_node;
    } else if (current_token.type == TOKEN_ID) {
        if (next_token.type == TOKEN_ASSIGN) {
            ASTNode* assign = ast_create_node(AST_ASSIGN, current_token.line, current_token.column);
            CHECK_NULL(assign);
            assign->data.assign.name = strdup(current_token.buffer);
            CHECK_NULL(assign->data.assign.name);
            CHECK(advance()); // consume ID
            CHECK(advance()); // consume '='
            CHECK(parse_value(&assign->data.assign.body));
            *node = assign;
        } else {
            // Function call or expression starting with ID: keep current_token on ID
            CHECK(parse_value(node));
        }
    } else {
        CHECK(parse_value(node));
    }

    return ERR_OK;
}

/**
 * @brief Parses statements separated by semicolons on one line.
 * @details Grammar: OTHER_MORE :: ; OTHER OTHER_MORE | EOL
 * @param node - AST_BLOCK node, statements are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_other_more(ASTNode* node) {
    if (current_token.type == TOKEN_SEMICOLON) {
        CHECK(advance());
        ASTNode* command_child_more = NULL;
        CHECK(parse_other(&command_child_more));
        if (command_child_more != NULL) {
            CHECK(ast_add_children(node, command_child_more));
        }
        CHECK(parse_other_more(node));
    } else {
        CHECK(expect_token(TOKEN_EOL));
    }
    return ERR_OK;
}

/**
 * @brief Parses the body of a function.
 * @details Grammar: FUNBODY :: VALUE EOL | EOL BLOCK
 * @param[out] node - created AST_BLOCK node or expression subtree
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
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
 * @return ERR_OK - if success
 *         ERR_SYNTAX - token isn't a type
 *         else - error from advance()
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
 * @brief Parses an optional type annotation (of a function or a variable).
 * @details Grammar: OPT_TYPE :: : TYPE | e
 *          If the type is present, it is saved to node->datatype.
 * @param node - AST_FUNDEF or AST_VAR node
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode parse_opt_type(ASTNode* node) {
    if (current_token.type == TOKEN_COLON) {
        CHECK(advance());
        /* Type conversion */
        node->datatype = token_to_ast_type_convert(&current_token);
        CHECK(parse_type());
    }
    // Else: epsilon (type inferred)
    return ERR_OK;
}

/**
 * @brief Parses the list of function definitions.
 * @details Grammar: FUNCS :: FUNDEF FUNCS | e
 *          Empty lines between functions are skipped.
 * @param node - AST_PROGRAM node, functions are added as its children
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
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

/* Entry point for the syntax analysis of the entire program (documented in parser.h) */
ErrorCode parse_program(Scanner* scanner, ASTNode** node) {
    if (scanner == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    current_scanner = scanner;
    CHECK(init_tokens());

    /* Create node for program */
    ASTNode* program = ast_create_node(AST_PROGRAM, current_token.line, current_token.column);
    CHECK_NULL(program);
    CHECK(parse_prologue());
    /* Store function nodes and increment their count */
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

/**
 * @brief Converts type keyword token to DataType
 * @param token - token with type keyword (Int, Double, String, Unit)
 * @return corresponding DataType, UNKNOWN_TYPE for other tokens
 */
static DataType token_to_ast_type_convert(Token* token) {
    switch (token->type) {
    case (TOKEN_INT):
        return INT_TYPE;
        break;
    case (TOKEN_STRING):
        return STRING_TYPE;
        break;
    case (TOKEN_DOUBLE):
        return DOUBLE_TYPE;
        break;
    case (TOKEN_UNIT):
        return UNIT_TYPE;
        break;
    default:
        return UNKNOWN_TYPE;
        break;
    }
}

/**
 * @brief Creates a parameter node and parses its type
 * @details Grammar: id : TYPE PARAM_MORE
 * @param node - AST_FUNDEF node, parameter is added as its child
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode param_node(ASTNode* node) {
    /* Create leaf with precedence SA function
     * It was created for identifiers and literals, but can also be used for identifiers only */
    ASTNode* param_leaf = ast_psa_leaf(&current_token);
    CHECK_NULL(param_leaf);
    CHECK(advance());
    CHECK(expect_token(TOKEN_COLON));
    /* Pass a data type, data types in AST are different, so convert it first */
    param_leaf->datatype = token_to_ast_type_convert(&current_token);
    CHECK(ast_add_children(node, param_leaf));
    CHECK(parse_type());
    CHECK(parse_param_more(node));
    return ERR_OK;
}

/**
 * @brief Creates an argument node
 * @details Grammar: TERM ARG_MORE
 * @param node - AST_CALL node, argument is added as its child
 * @return ERR_OK - if success
 *         ERR_SYNTAX - syntax error
 *         else - error from scanner or internal error
 */
static ErrorCode arg_node(ASTNode* node) {
    /* Create leaf for function arguments
     * ast_psa_leaf returns node of type AST_IDENTIFIER or AST_LITERAL */
    ASTNode* arg_leaf = ast_psa_leaf(&current_token);
    CHECK_NULL(arg_leaf);
    CHECK(advance());
    CHECK(ast_add_children(node, arg_leaf));
    CHECK(parse_arg_more(node));
    return ERR_OK;
}

/**
 * @brief Marks variable declaration as constant (val)
 * @param node - AST_VAR node
 * @return ERR_OK
 */
static ErrorCode set_as_constant(ASTNode* node) {
    /* Set node parameter that it's a constant */
    node->data.var_decl.is_const = true;
    return ERR_OK;
}
