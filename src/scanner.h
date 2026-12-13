#include "error.h"
#include <stdio.h>
/**
 * @file scanner.h
 * @brief Token data type for scanner automat
 *
 * @details Declares the types needed to run the scanner automat:
 *          token types, automat states, token, dynamic buffer and scanner context.
 *
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @date 2026-10-12
 */

#ifndef SCANNER_HEADER
#define SCANNER_HEADER
#include <stdbool.h>

/**
 * @brief Appends a character to the scanner buffer
 * @details On allocation failure returns ERR_INTERNAL from the calling function.
 * @param scanner - scanner context
 * @param ch - character to append
 */
#define APPEND_CHAR(scanner, ch)                                                                                       \
    do {                                                                                                               \
        if (!string_append(&(scanner)->buffer, (ch))) {                                                                \
            return error_report(ERR_INTERNAL, NO_POS, NO_POS);                                                         \
        }                                                                                                              \
    } while (0)

/* To avoid cyclic dependency of headers */
struct ADTStack;

/** @brief Initial capacity of the dynamic buffer */
#define MIN_BUFFER_SIZE 32

/**
 * @brief Token types
 * @details Describes token types that are passed from the scanner to the parser.
 */
typedef enum {
    TOKEN_MAIN,           ///< \@main
    TOKEN_ID,             ///< identifier
    TOKEN_INT_NUMBER,     ///< integer literal
    TOKEN_DOUBLE_NUMBER,  ///< double literal
    TOKEN_STRING_LITERAL, ///< string literal
    TOKEN_EOL,            ///< end of line
    TOKEN_EOF,            ///< end of file
    TOKEN_DOT,            ///< `.`
    TOKEN_COLON,          ///< `:`
    TOKEN_COMMA,          ///< `,`
    TOKEN_SEMICOLON,      ///< `;`

    /* TOKENS FOR OPERATIONS */
    TOKEN_MUL,           ///< `*`
    TOKEN_SLASH,         ///< `/`
    TOKEN_PLUS,          ///< `+`
    TOKEN_MINUS,         ///< `-`
    TOKEN_UNARY_MINUS,   ///< unary `-`
    TOKEN_LESS,          ///< `<`
    TOKEN_LESS_EQUAL,    ///< `<=`
    TOKEN_GREATER,       ///< `>`
    TOKEN_GREATER_EQUAL, ///< `>=`
    TOKEN_ASSIGN,        ///< `=`
    TOKEN_EQ,            ///< `==`
    TOKEN_NEQ,           ///< `!=`
    TOKEN_LPAREN,        ///< `(`
    TOKEN_RPAREN,        ///< `)`

    /* TOKENS FOR INDENTATION */
    TOKEN_INDENT, ///< indentation level increased
    TOKEN_DEDENT, ///< indentation level decreased

    /* TOKENS FOR KEYWORDS */
    TOKEN_DEF,    ///< def
    TOKEN_DO,     ///< do
    TOKEN_DOUBLE, ///< Double
    TOKEN_ELSE,   ///< else
    TOKEN_IF,     ///< if
    TOKEN_IMPORT, ///< import
    TOKEN_INT,    ///< Int
    TOKEN_RETURN, ///< return
    TOKEN_STRING, ///< String
    TOKEN_THEN,   ///< then
    TOKEN_UNIT,   ///< Unit
    TOKEN_VAL,    ///< val
    TOKEN_VAR,    ///< var
    TOKEN_WHILE,  ///< while
} TokenTypes;

/**
 * @brief States of the scanner automat
 * @details Based on the current state, the scanner decides how to classify the read character(s).
 */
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
    STATE_BLOCK_INSIDE_BLOCK,
} States;

/**
 * @brief Dynamic string buffer
 * @details Stores the lexeme being read; grows automatically when it is full.
 */
typedef struct {
    char* data;      ///< null-terminated content
    size_t length;   ///< number of stored characters (without '\0')
    size_t capacity; ///< allocated size of data
} DynamicBuffer;

/**
 * @brief Token structure
 * @details Contains all the information about a token required by the parser:
 *          its type, lexeme, position in the source file and trailing comma flag.
 */
typedef struct {
    TokenTypes type;     ///< token type
    char* buffer;        ///< lexeme; points to the scanner buffer, valid until the next get_next_token() call
    int line;            ///< line of the token in the source file
    int column;          ///< column of the token in the source file
    bool trailing_comma; ///< token was read after a comma followed by end of line inside parentheses
} Token;

/**
 * @brief Scanner context
 * @details Keeps the state of the scanner between get_next_token() calls.
 */
typedef struct Scanner {
    FILE* file;                    ///< source file being read
    DynamicBuffer buffer;          ///< buffer for the lexeme being read
    int line;                      ///< current line in the source file
    int column;                    ///< current column in the source file
    bool start_of_line;            ///< only whitespaces were read on the current line so far
    struct ADTStack* indent_stack; ///< stack of indentation levels (for INDENT/DEDENT)
    int dedents_num;               ///< number of DEDENT tokens that still have to be returned
    int inside_parentheses;        ///< parentheses nesting depth (indentation is ignored inside)
    bool ends_trailing_comma;      ///< last comma inside parentheses was followed by end of line
    int comment_depth;             ///< nesting depth of block comments
    bool comment_with_eol;         ///< end of line was read inside a block comment
} Scanner;

/** @brief Pair of a keyword string and its token type */
typedef struct {
    const char* keyword; ///< keyword text
    TokenTypes token;    ///< token type of the keyword
} Keyword;

/** @brief Table of all keywords (defined in scanner.c) */
extern const Keyword keyword_def[];

/**
 * @brief Initializes the scanner
 * @param scanner - scanner context to initialize
 * @param file - opened file to read from
 * @return ERR_OK on success, ERR_INTERNAL on allocation failure
 */
ErrorCode scanner_init(Scanner* scanner, FILE* file);

/**
 * @brief Reads the next token from the source file
 * @details Reads the file character by character and moves through the automat states
 *          until a whole lexeme is read. Then fills the token with its type, line and column.
 *
 * @param token - output token
 * @param scanner_context - scanner context; stores the current line and column
 *        and the dynamic buffer the lexeme is written to
 * @return ERR_OK on success, ERR_LEXICAL on a lexical error, ERR_INTERNAL on allocation failure
 */
ErrorCode get_next_token(Token* token, Scanner* scanner_context);

/**
 * @brief Scanner destructor
 * @details Closes the file and frees all memory allocated by the scanner.
 * @param scanner - scanner context
 */
void scanner_free(Scanner* scanner);
#endif
