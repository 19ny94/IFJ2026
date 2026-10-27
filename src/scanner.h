/**
 * @file scanner.h
 * @brief Token data type for scanner automat
 * @detail Declaring the types that will be needed when running the scanner through the scanner
 * automat
 *
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @date 2026-10-12
 */

/* Define header guard*/
#ifndef SCANNER_HEADER
#define SCANNER_HEADER

typedef enum {
    TOKEN_ID,
    TOKEN_INT,
    TOKEN_FLOAT,
    TOKEN_KEY_WORD,
    TOKEN_STRING,
    TOKEN_EOL,
    TOKEN_EOF,
    TOKEN_DOT, // "."

    /* TOKENS FOR OPERATIONS*/
    /* Unary tokens produced ONLY by parser*/
    TOKEN_UNARY_PLUS,  // Unary(+)
    TOKEN_UNARY_MINUS, // Unary(-)
    TOKEN_MUL,         // *
    TOKEN_DIV,         // / OR TOKEN_SLASH
    TOKEN_ADD,         // +
    TOKEN_SUB,         // -
    TOKEN_L,           // <
    TOKEN_LE,          // <=
    TOKEN_G,           // >
    TOKEN_GE,          // >=
    TOKEN_EQ,          // ==
    TOKEN_NEQ,         // !=
    TOKEN_LPAREN,      // (
    TOKEN_RPAREN,      //  )
} TokenTypes;
// An enum that describes token types for subsequent transmission to the parser automat
typedef enum {
    STATE_START,
    STATE_ID,
    STATE_INT,
    STATE_FLOAT,
    STATE_EXPONENT_START,
    STATE_EXPONENT_DIGIT,
    STATE_EXPONENT_SIGN,
    STATE_STRING,
} States;
// An enum that describes states based on which we will classify the received character(s) by type
typedef struct {
    TokenTypes type;
    char* buffer;
} Token;
// Declaring the structure of the token itself, which must contain all the information required by
// the parser

#endif
