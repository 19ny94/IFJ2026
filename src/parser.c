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
#include "scanner.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief The current token being processed, received from the lexical analyzer.
 */
static Token current_token;

/**
 * @brief Flag to track if the @main annotation has already been encountered.
 */
static bool main_declared = false;

/* Forward declarations for recursive descent functions */
static ERROR_CODE parse_funcs(void);
static ERROR_CODE parse_fundef(void);
static ERROR_CODE parse_main(void);
static ERROR_CODE parse_param_list(void);
static ERROR_CODE parse_param_more(void);
static ERROR_CODE parse_type(void);
static ERROR_CODE parse_opt_type(void);
static ERROR_CODE parse_funbody(void);

/**
 * @brief Requests the next token from the lexical analyzer (scanner).
 * @details Advances the syntax analyzer by one token in the input stream.
 */
static ERROR_CODE advance() {
    // current_token = get_next_token(); // not implemented yet
    // if (current_token == NULL) return error_report(ERROR_CODE, current_token.line, current_token.column);
    // return ERR_OK;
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
 * @brief Parses the body of a function.
 * @details Grammar: FUNBODY :: VALUE EOL | EOL BLOCK
 */
static ERROR_CODE parse_funbody(void) {
    if (current_token.type == TOKEN_EOL) {
        CHECK(advance());
        // TODO: CHECK(parse_block());
    } else {
        // TODO: CHECK(parse_value_or_expression());
        CHECK(expect_token(TOKEN_EOL));
    }
    return ERR_OK;
}

/**
 * @brief Parses supported data types.
 * @details Grammar: TYPE :: Unit | Int | Double | String
 */
static ERROR_CODE parse_type(void) {
    if (current_token.type == TOKEN_UNIT ||
        current_token.type == TOKEN_INT ||
        current_token.type == TOKEN_DOUBLE ||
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
 * @details Performs initial fetching of the first token, calls the prologue
 *          parser, and will handle subsequent top-level constructs (functions).
 *
 * @return int Returns 0 upon successful parsing of the entire program.
 */

ERROR_CODE parse_program(void) {
    CHECK(advance());
    CHECK(parse_prologue());
    CHECK(parse_funcs());
    CHECK(expect_token(TOKEN_EOF));

    // After parsing the whole file, ensure that @main was actually declared
    if (!main_declared) {
        // Error: Program must contain exactly one @main entry point
        return error_report(ERR_UNDEFINED, current_token.line, current_token.column);
    }

    return ERR_OK;
}
