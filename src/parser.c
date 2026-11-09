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
static ERROR_CODE parse_arg(void);
static ERROR_CODE parse_arg_more(void);
static ERROR_CODE parse_if(void);
static ERROR_CODE parse_while(void);
static ERROR_CODE parse_block(void);
static ERROR_CODE parse_command(void);
static ERROR_CODE parse_command_more(void);
static ERROR_CODE parse_other(void);
static ERROR_CODE parse_other_more(void);
static ERROR_CODE parse_funcs(void);
static ERROR_CODE parse_fundef(void);
static ERROR_CODE parse_main(void);
static ERROR_CODE parse_param_list(void);
static ERROR_CODE parse_param_more(void);
static ERROR_CODE parse_type(void);
static ERROR_CODE parse_opt_type(void);
static ERROR_CODE parse_funbody(void);
static ERROR_CODE parse_value(void);

/**
 * @brief Requests the next token from the lexical analyzer (scanner).
 * @details Advances the syntax analyzer by one token in the input stream.
 */
static ERROR_CODE advance(void) {
    if (current_scanner == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    // Вызываем функцию сканера (посмотри точный порядок аргументов в scanner.h —
    // обычно это либо get_next_token(current_scanner, &current_token),
    // либо get_next_token(&current_token, current_scanner))
    return get_next_token(&current_token, current_scanner);
}

/**
 * @brief Checks if the current token matches the expected identifier.
 * @details If the current token is an identifier (`TOKEN_ID`) and its name
 *          matches the given @p id, it advances to the next token.
 *
 * @param[in] id The expected identifier name (e.g., "ifj26").
 *
 * @note Terminates the program with exit code 2 (Syntax Error) upon mismatch.
 */
static ERROR_CODE expect_id(const char* id) {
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
 * @note Terminates the program with exit code 2 (Syntax Error) upon mismatch.
 */
static ERROR_CODE expect_token(TokenTypes type) {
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
static ERROR_CODE parse_arg(void) {
    if (current_token.type == TOKEN_ID || current_token.type == TOKEN_INT_NUMBER ||
        current_token.type == TOKEN_DOUBLE_NUMBER || current_token.type == TOKEN_STRING ||
        current_token.type == TOKEN_ESCAPE_STRING) {
        CHECK(advance());
        CHECK(parse_arg_more());
    }
    // Else: epsilon
    return ERR_OK;
}

/**
 * @brief Parses subsequent function arguments separated by commas.
 * @details Grammar: ARG_MORE :: , ARG | e
 */
static ERROR_CODE parse_arg_more(void) {
    if (current_token.type == TOKEN_COMMA) {
        CHECK(advance());
        if (current_token.type == TOKEN_ID || current_token.type == TOKEN_INT_NUMBER ||
            current_token.type == TOKEN_DOUBLE_NUMBER || current_token.type == TOKEN_STRING ||
            current_token.type == TOKEN_ESCAPE_STRING) {
            CHECK(advance());
            CHECK(parse_arg_more());
        } else {
            return error_report(ERR_SYNTAX, current_token.line, current_token.column);
        }
    }
    // Else: epsilon
    return ERR_OK;
}

static ERROR_CODE parse_param_more(void) {
    if (current_token.type == TOKEN_COMMA) {
        CHECK(advance());
        if (current_token.type == TOKEN_ID) {
            CHECK(advance());
            CHECK(expect_token(TOKEN_COLON));
            CHECK(parse_type());
            CHECK(parse_param_more());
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
static ERROR_CODE parse_prologue() {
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
static ERROR_CODE parse_main(void) {
    if (current_token.type == TOKEN_MAIN) {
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
static ERROR_CODE parse_if(void) {
    CHECK(expect_token(TOKEN_IF));
    CHECK(parse_value());
    CHECK(expect_token(TOKEN_THEN));
    CHECK(parse_block());
    CHECK(expect_token(TOKEN_ELSE));
    CHECK(parse_block());
    return ERR_OK;
}

/**
 * @brief Parses a while loop control structure.
 * @details Grammar: WHILE :: while expression do BLOCK
 */
static ERROR_CODE parse_while(void) {
    CHECK(expect_token(TOKEN_WHILE));
    CHECK(parse_value());
    CHECK(expect_token(TOKEN_DO));
    CHECK(parse_block());
    return ERR_OK;
}

static ERROR_CODE parse_fundef(void) {
    CHECK(parse_main());
    CHECK(expect_token(TOKEN_DEF));
    CHECK(expect_token(TOKEN_ID)); // Function name
    CHECK(expect_token(TOKEN_LPAREN));
    CHECK(parse_param_list());
    CHECK(expect_token(TOKEN_RPAREN));
    CHECK(parse_opt_type());
    CHECK(expect_token(TOKEN_ASSIGN)); // '='
    CHECK(parse_funbody());

    return ERR_OK;
}

/**
 * @brief Parses function parameters.
 * @details Grammar: PARAM :: e | id : TYPE PARAM_MORE
 */
static ERROR_CODE parse_param_list(void) {
    if (current_token.type == TOKEN_ID) {
        CHECK(advance()); // Parameter identifier
        CHECK(expect_token(TOKEN_COLON));
        CHECK(parse_type());
        CHECK(parse_param_more());
    }
    // Else: epsilon
    return ERR_OK;
}

/**
 * @brief Parses a block of commands.
 * @details Grammar: BLOCK :: EOL INDENT COMMAND DEDENT
 */
static ERROR_CODE parse_block(void) {
    CHECK(expect_token(TOKEN_EOL));
    CHECK(expect_token(TOKEN_INDENT));
    CHECK(parse_command());
    CHECK(expect_token(TOKEN_DEDENT));
    return ERR_OK;
}

/**
 * @brief Parses commands sequence.
 * @details Grammar: COMMAND :: COMMAND_LIST COMMAND_MORE
 */
static ERROR_CODE parse_command(void) {
    if (current_token.type == TOKEN_IF) {
        CHECK(parse_if());
    } else if (current_token.type == TOKEN_WHILE) {
        CHECK(parse_while());
    } else {
        CHECK(parse_other());
        CHECK(parse_other_more());
    }
    CHECK(parse_command_more());
    return ERR_OK;
}

/**
 * @brief Parses a value, literal, identifier, or parenthesized expression.
 * @details Acts as a robust placeholder/base for expressions in assignments and conditions.
 */
static ERROR_CODE parse_value(void) {
    // Если это открывающая скобка — разбираем выражение внутри скобок
    if (current_token.type == TOKEN_LPAREN) {
        CHECK(advance());
        CHECK(parse_value());
        CHECK(expect_token(TOKEN_RPAREN));
    }
    // Если это идентификатор (переменная или потенциальный вызов функции)
    else if (current_token.type == TOKEN_ID) {
        CHECK(advance());
        // Если сразу идет открывающая скобка, значит это вызов функции в выражении
        if (current_token.type == TOKEN_LPAREN) {
            CHECK(advance());
            CHECK(parse_arg());
            CHECK(expect_token(TOKEN_RPAREN));
        }
    }
    // Если это любой литерал (число, строка и т.д.) — просто проталкиваем дальше
    else if (current_token.type == TOKEN_INT_NUMBER || current_token.type == TOKEN_DOUBLE_NUMBER ||
             current_token.type == TOKEN_STRING || current_token.type == TOKEN_ESCAPE_STRING) {
        CHECK(advance());
    } else {
        return error_report(ERR_SYNTAX, current_token.line, current_token.column);
    }

    // TODO: Здесь в будущем можно добавить проверку бинарных операторов (+, -, *, /, ==, <, > и
    // т.д.)

    return ERR_OK;
}

static ERROR_CODE parse_command_more(void) {
    if (current_token.type != TOKEN_DEDENT && current_token.type != TOKEN_EOF) {
        CHECK(parse_command());
    }
    return ERR_OK;
}

static ERROR_CODE parse_other(void) {
    if (current_token.type == TOKEN_VAL || current_token.type == TOKEN_VAR) {
        CHECK(advance()); // val / var
        CHECK(expect_token(TOKEN_ID));
        CHECK(parse_opt_type());
        CHECK(expect_token(TOKEN_ASSIGN));
        CHECK(parse_value());
    } else if (current_token.type == TOKEN_RETURN) {
        CHECK(advance());
        // RET_VAL :: VALUE | e
        if (current_token.type != TOKEN_SEMICOLON && current_token.type != TOKEN_EOL) {
            CHECK(parse_value());
        }
    } else if (current_token.type == TOKEN_ID) {
        CHECK(advance());
        if (current_token.type == TOKEN_ASSIGN) { // ASSIGN :: id = VALUE
            CHECK(advance());
            CHECK(parse_value());
        } else if (current_token.type == TOKEN_LPAREN) { // FUNCALL
            CHECK(advance());
            CHECK(parse_arg());
            CHECK(expect_token(TOKEN_RPAREN));
        }
    }
    return ERR_OK;
}

static ERROR_CODE parse_other_more(void) {
    if (current_token.type == TOKEN_SEMICOLON) {
        CHECK(advance());
        CHECK(parse_other());
        CHECK(parse_other_more());
    } else {
        CHECK(expect_token(TOKEN_EOL));
    }
    return ERR_OK;
}

/**
 * @brief Parses the body of a function.
 * @details Grammar: FUNBODY :: VALUE EOL | EOL BLOCK
 */
static ERROR_CODE parse_funbody(void) {
    if (current_token.type == TOKEN_EOL) {
        CHECK(parse_block());
    } else {
        CHECK(parse_value());
        CHECK(expect_token(TOKEN_EOL));
    }
    return ERR_OK;
}

/**
 * @brief Parses supported data types.
 * @details Grammar: TYPE :: Unit | Int | Double | String
 */
static ERROR_CODE parse_type(void) {
    if (current_token.type == TOKEN_UNIT || current_token.type == TOKEN_INT ||
        current_token.type == TOKEN_DOUBLE || current_token.type == TOKEN_STRING) {
        CHECK(advance());
        return ERR_OK;
    }
    return error_report(ERR_SYNTAX, current_token.line, current_token.column);
}

/**
 * @brief Parses an optional return type annotation.
 * @details Grammar: OPT_TYPE :: : TYPE | e
 */
static ERROR_CODE parse_opt_type(void) {
    if (current_token.type == TOKEN_COLON) {
        CHECK(advance());
        CHECK(parse_type());
    }
    // Else: epsilon (type inferred)
    return ERR_OK;
}

/**
 * @brief Parses the list of function definitions.
 * @details Grammar: FUNCS :: FUNDEF FUNCS | e
 */
static ERROR_CODE parse_funcs(void) {
    // Skip EOLs
    while (current_token.type == TOKEN_EOL) {
        CHECK(advance());
    }

    // Check if the next token starts a function definition (@main or def)
    if (current_token.type == TOKEN_MAIN || current_token.type == TOKEN_DEF) {
        CHECK(parse_fundef());
        CHECK(parse_funcs());
    }
    // Else: epsilon (end of function list)
    return ERR_OK;
}

/**
 * @brief Entry point for the syntax analysis of the entire program.
 * @param[in,out] scanner Pointer to the initialized lexical analyzer.
 */
ERROR_CODE parse_program(Scanner* scanner) {
    if (scanner == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    current_scanner = scanner;

    CHECK(advance());
    CHECK(parse_prologue());

    // Skip EOLs after prologue
    while (current_token.type == TOKEN_EOL) {
        CHECK(advance());
    }

    CHECK(parse_funcs());

    // Skip EOLs after functions
    while (current_token.type == TOKEN_EOL) {
        CHECK(advance());
    }

    CHECK(expect_token(TOKEN_EOF));

    // After parsing the whole file, ensure that @main was actually declared
    if (!main_declared) {
        return error_report(ERR_UNDEFINED, current_token.line, current_token.column);
    }

    return ERR_OK;
}
