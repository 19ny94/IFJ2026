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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief The current token being processed, received from the lexical analyzer.
 */
static Token current_token;

/**
 * @brief Requests the next token from the lexical analyzer (scanner).
 * @details Advances the syntax analyzer by one token in the input stream.
 */
static void advance() {
    // current_token = get_next_token(); // а это функция сканера, чтобы получать токены, её пока нет :(
}

/**
 * @brief Checks if the current token matches the expected keyword.
 * @details If the current token is a keyword and its value matches 
 *          the given @p keyword, it advances to the next token.
 *          Otherwise, prints an error message to stderr and terminates with error code 2.
 *
 * @param[in] keyword The expected keyword string (e.g., "import").
 * 
 * @note Terminates the program with exit code 2 (Syntax Error) upon mismatch.
 */
static void expect_keyword(const char* keyword) {
    if (current_token.type == TOKEN_KEY_WORD && strcmp(current_token.buffer, keyword) == 0) {
        advance();
    } else {
        fprintf(stderr, "Syntax Error (error 2): Expected keyword '%s'\n", keyword);
        exit(2);
    }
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
static void expect_id(const char* id) {
    if (current_token.type == TOKEN_ID && strcmp(current_token.buffer, id) == 0) {
        advance();
    } else {
        fprintf(stderr, "Syntax Error (error 2): Expected identifier '%s'\n", id);
        exit(2);
    }
}

/**
 * @brief Checks if the type of the current token matches the expected type.
 * @details If the `current_token.type` matches @p type, it advances 
 *          to the next token using advance().
 *
 * @param[in] type The expected token type from TokenTypes (e.g., TOKEN_DOT, TOKEN_MUL).
 * 
 * @note Terminates the program with exit code 2 (Syntax Error) upon mismatch.
 */
static void expect_token(TokenTypes type) {
    if (current_token.type == type) {
        advance();
    } else {
        fprintf(stderr, "Syntax Error (error 2): Unexpected token type\n");
        exit(2);
    }
}

/**
 * @brief Performs syntax analysis of the mandatory IFJ26 program prologue.
 * @details Expects a strictly defined token sequence:
 *          `import ifj26.*`
 *          Generates a syntax error if any deviation is found.
 */
void parse_prologue() {
    expect_keyword("import");
    expect_id("ifj26");
    expect_token(TOKEN_DOT);
    expect_token(TOKEN_MUL);
}

/**
 * @brief Entry point for the syntax analysis of the entire program.
 * @details Performs initial fetching of the first token, calls the prologue 
 *          parser, and will handle subsequent top-level constructs (functions).
 *
 * @return int Returns 0 upon successful parsing of the entire program.
 */
int parse_program() {
    advance();

    parse_prologue();

    // parse_top_level_list(); // вот ну пока не имплементовано, да ок?

    return 0;
}
