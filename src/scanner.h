#include "error.h"
#include <stdio.h>
/**
 * @file scanner.h
 * @brief Token data type for scanner automat
 *
 * @details Declaring the types that will be needed when running the scanner through the scanner
 * automat
 *
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @date 2026-10-12
 */

#ifndef SCANNER_HEADER
#define SCANNER_HEADER
#include <stdbool.h>

#define APPEND_CHAR(scanner, ch)                                                                                       \
    do {                                                                                                               \
        if (!string_append(&(scanner)->buffer, (ch))) {                                                                \
            return error_report(ERR_INTERNAL, NO_POS, NO_POS);                                                         \
        }                                                                                                              \
    } while (0)

/* For avoid cycle dependence of headers*/
struct ADTStack;

#define MIN_BUFFER_SIZE 32

typedef enum {
    TOKEN_MAIN,
    TOKEN_ID,
    TOKEN_INT_NUMBER,
    TOKEN_DOUBLE_NUMBER,
    TOKEN_STRING_LITERAL,
    TOKEN_EOL,
    TOKEN_EOF,
    TOKEN_DOT,
    TOKEN_COLON,
    TOKEN_COMMA,
    TOKEN_SEMICOLON,

    /* TOKENS FOR OPERATIONS */
    TOKEN_MUL,            // *
    TOKEN_SLASH,          // /
    TOKEN_PLUS,           // +
    TOKEN_MINUS,          // -
    TOKEN_UNARY_MINUS,    // unary-
    TOKEN_LESS,           // <
    TOKEN_LESS_EQUAL,     // <=
    TOKEN_GREATER,        // >
    TOKEN_GREATER_EQUAL,  // >=
    TOKEN_ASSIGN,         // =
    TOKEN_EQ,             // ==
    TOKEN_NEQ,            // !=
    TOKEN_LPAREN,         // (
    TOKEN_RPAREN,         //  )
    TOKEN_UNARY_NEGATION, // !
    TOKEN_AND,            // &&
    TOKEN_OR,             // ||

    /* TOKENS FOR INDENTATION */
    TOKEN_INDENT,
    TOKEN_DEDENT,

    /* TOKENS FOR KEYWORD */
    TOKEN_DEF,
    TOKEN_DO,
    TOKEN_DOUBLE,
    TOKEN_ELSE,
    TOKEN_IF,
    TOKEN_IMPORT,
    TOKEN_INT,
    TOKEN_RETURN,
    TOKEN_STRING,
    TOKEN_THEN,
    TOKEN_UNIT,
    TOKEN_VAL,
    TOKEN_VAR,
    TOKEN_WHILE,
    TOKEN_BOOLEAN,
    TOKEN_TRUE,
    TOKEN_FALSE,
} TokenTypes;
// An enum that describes token types for subsequent transmission to the parser automat
typedef enum {
    STATE_START,
    STATE_ID,
    STATE_UNDERLINE_ID,
    STATE_UNDERLINE_INT,
    STATE_DOT,
    STATE_DOT_CHECK,
    STATE_UNDERLINE_DOUBLE,
    STATE_INT,
    STATE_DOUBLE,
    STATE_EXPONENT_START,
    STATE_EXPONENT_DIGIT,
    STATE_EXPONENT_SIGN,
    STATE_UNDERLINE_EXPONENT,
    STATE_STRING_QUOTE_1,
    STATE_STRING_QUOTE_2,
    STATE_STRING_MULTI,
    STATE_STRING_MULTI_END,
    STATE_STRING_MULTI_END_2,
    STATE_MAIN,
    STATE_MAIN_2,
    STATE_MAIN_3,
    STATE_MAIN_4,
    STATE_STRING,
    STATE_STRING_ESCAPE,
    STATE_LESS,
    STATE_GREATER,
    STATE_SLASH,
    STATE_EQ,
    STATE_NOT_EQ,
    STATE_COMMENT_LINE,
    STATE_COMMENT_BLOCK_STAR,
    STATE_COMMENT_BLOCK,
    STATE_ZERO,
    STATE_BAD_SUFFIX,
    STATE_AND,
    STATE_OR,
} States;
// An enum that describes states based on which we will classify the received character(s) by type
typedef struct {
    char* data;
    size_t length;
    size_t capacity;
} DynamicBuffer;
typedef struct {
    TokenTypes type;
    char* buffer;
    int line;
    int column;
    bool trailing_comma;
} Token;
// Declaring the structure of the token itself, which must contain all the information required by
// the parser
typedef struct Scanner {
    FILE* file;
    DynamicBuffer buffer;
    int line;
    int column;
    /* there wasn't any other symbol, except whitespaces */
    bool start_of_line;
    /* Stack for indents/dedents */
    struct ADTStack* indent_stack;
    /* For return several dedents we count them */
    int dedents_num;
    /* If we inside parentheses - we also need
     * to control indentation */
    int inside_parentheses;
    /* handle trailing comma */
    bool ends_trailing_comma;
} Scanner;

/**
 * @brief Pair of token and string that represent keyword */
typedef struct {
    const char* keyword;
    TokenTypes token;
} Keyword;

extern const Keyword keyword_def[];

/**
 * @brief scanner initialization function
 * @param Scanner* scanner - scanner context
 * @param FILE* file- an opened file, that we read
 */
ErrorCode scanner_init(Scanner* scanner, FILE* file);

/**
 * @brief Decides whether the token is a keyword or an identifier
 * @details Compares token's buffer with every word in keyword table.
 *          If a match is found, token type is changed to the matching keyword type,
 *          otherwise token type is set to TOKEN_ID.
 *
 * @param Token *token - token read in identifier state, buffer must be null-terminated
 */

void scanner_free(Scanner* scanner);
void is_keyword(Token* token);

/**
 * @brief Creates new token from file text
 * @details By scanning the file character by character, we read characters that allow us to
 * transition to the desired states, where we continue reading and processing other characters, or
 * return a token with a specific type, row, and column indicating its location.
 *
 * @param Token* token - token read in identifier state, buffer must be null-terminated
 * @param Scanner* scanner_context - the scanner's context, in which—throughout the entire
 * compilation process—we store the line and column where we were when we read the last lexeme, and
 * where we write lexemes as we read them, into a dynamic buffer
 * @return function returns nothing, but we changing out Token inside the function or we can call
 * the error_report function from error file
 */
ErrorCode get_next_token(Token* token, Scanner* scanner_context);

/**
 * @brief Scanner destructor(free all allocated by scanner memory)
 * @param Scanner *scanner - scanner structure
 *
 * */
void scanner_free(Scanner* scanner);
#endif
