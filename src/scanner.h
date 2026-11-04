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
#define KEYWORD_NUM 14
#include <stdbool.h>

const int MIN_BUFFER_SIZE = 32;

#define MIN_BUFFER_SIZE 32

typedef enum {
    TOKEN_ID,
    TOKEN_EOL,
    TOKEN_EOF,
    TOKEN_ESCAPE_STRING,

    /* TOKENS FOR OPERATIONS */
    TOKEN_MUL,           // *
    TOKEN_SLASH,         // /
    TOKEN_PLUS,          // +
    TOKEN_MINUS,         // -
    TOKEN_UNARY_MINUS,   // unary-
    TOKEN_LESS,          // <
    TOKEN_LESS_EQUAL,    // <=
    TOKEN_GREATER,       // >
    TOKEN_GREATER_EQUAL, // >=
    TOKEN_ASSIGN,        // =
    TOKEN_EQ,            // ==
    TOKEN_NEQ,           // !=
    TOKEN_LPAREN,        // (
    TOKEN_RPAREN,        //  )
    //

    /* TOKENS FOR KEYWORD */
    TOKEN_DOT,
    TOKEN_COLON,
    TOKEN_COMMA,
    TOKEN_MAIN, // temporarily until merge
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
} TokenTypes;
// An enum that describes token types for subsequent transmission to the parser automat
typedef enum {
    STATE_START,
    STATE_ID,
    STATE_UNDERLINE_ID,
    STATE_UNDERLINE_INT,
    STATE_UNDERLINE_FLOAT,
    STATE_INT,
    STATE_FLOAT,
    STATE_EXPONENT_START,
    STATE_EXPONENT_DIGIT,
    STATE_EXPONENT_SIGN,
    STATE_STRING_QUOTE_1,
    STATE_STRING_QUOTE_2,
    STATE_STRING_MULTI,
    STATE_STRING_MULTI_END,
    STATE_STRING_MULTI_END_2,
    STATE_STRING,
    STATE_LESS,
    STATE_GREATER,
    STATE_SLASH,
    STATE_EQ,
    STATE_NOT_EQ,
    STATE_COMMENT_LINE,
    STATE_COMMENT_BLOCK_STAR,
    STATE_COMMENT_BLOCK,
} States;
typedef struct {
    char* data;
    size_t length;
    size_t capacity;
} DynamicBuffer;
typedef enum {
    EOL_FORBIDDEN,
    EOL_OPTIONAL,
    EOL_REQUIRED,
} EOLRule;
// An enum that describes states based on which we will classify the received character(s) by type
typedef struct {
    TokenTypes type;
    char* buffer;
    int line;
    int column;
} Token;
// Declaring the structure of the token itself, which must contain all the information required by
// the parser
typedef struct {
    FILE* file;
    DynamicBuffer* data;
    int line;
    int column;
} Scanner;

/**
 * @brief Pair of token and string that represent keyword*/
typedef struct {
    const char* keyword;
    TokenTypes token;
} Keyword;

const Keyword keyword_def[] = {
    {"def", TOKEN_DEF},   {"do", TOKEN_DO},         {"Double", TOKEN_DOUBLE},
    {"else", TOKEN_ELSE}, {"if", TOKEN_IF},         {"import", TOKEN_IMPORT},
    {"Int", TOKEN_INT},   {"return", TOKEN_RETURN}, {"String", TOKEN_STRING},
    {"then", TOKEN_THEN}, {"Unit", TOKEN_UNIT},     {"val", TOKEN_VAL},
    {"var", TOKEN_VAR},   {"while", TOKEN_WHILE},
};

/**
 * @brief scanner initialization function
 */
void scanner_init(Scanner* scanner, FILE* file);

/**
 * @brief Decides whether the token is a keyword or an identifier
 * @details Compares token's buffer with every word in keyword table.
 *          If a match is found, token type is changed to the matching keyword type,
 *          otherwise token type is set to TOKEN_ID.
 *
 * @param Token *token - token read in identifier state, buffer must be null-terminated
 * @return true  - if token is a keyword
 *         false - if token is an identifier
 */
bool is_keyword(Token* token);

void get_next_token(Token* token, Scanner* scanner_context, EOLRule eol_rule);
#endif
