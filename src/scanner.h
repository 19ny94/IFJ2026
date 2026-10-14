/**
 * @file scanner.h
 * @brief Token data type for scanner automat
 * @detail Declaring the types that will be needed when running the scanner through the scanner
 * automat
 *
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @date 2026-10-12
 */

typedef enum {
    TOKEN_ID,
    TOKEN_INT,
    TOKEN_FLOAT,
    TOKEN_OPERATION,
    TOKEN_KEY_WORD,
    TOKEN_SLASH,
    TOKEN_STRING,
    TOKEN_EOL,
    TOKEN_EOF,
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