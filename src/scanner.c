/**
 * @file scanner.c
 * @brief Implementation file of scanner
 * @details This module reads the input stream of characters and converts
 *         it into a sequence of lexemes (tokens). Its operation is based on
 *         a deterministic finite automaton (DFA) that recognizes keywords,
 *         identifiers, numeric and string literals, as well as operators.
 *c
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @date 2026-10-26
 */
#include "scanner.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief char reading function
 */
static int next_char(Scanner* scanner) {
    int ch = fgetc(scanner->file); // reading next char in file
    if (ch == EOF)
        return ch; // if eof we just return eof without increasing column or line
    switch (ch) {
    case '\t':                // if we see tabulation
        scanner->column += 4; // normally 4 spaces
        break;

    case '\n':               // if we see newline
        scanner->line++;     // next line
        scanner->column = 1; // first symbol of line
        break;

    case '\r':
        scanner->column = 1; // return to the first symbol
        break;

    default:
        scanner->column += 1; // every other example
        break;
    }
    return ch; // and returning char
}
/**
 * @brief rollback function
 */
static void prev_char(Scanner* scanner, int ch) {
    ungetc(ch, scanner->file); // rolling back
    if (scanner->column > 1) {
        scanner->column--; // decreasing column value
    }
}
/**
 * @brief dynamic buffer initialization function
 */
static bool string_init(DynamicBuffer* buffer) {
    buffer->data = malloc(MIN_BUFFER_SIZE);
    if (buffer->data == NULL) { // if malloc fails
        return false;
    }
    buffer->length = 0;
    buffer->data[0] = '\0'; // Add a terminating character to make it easier to clear the string
    buffer->capacity = MIN_BUFFER_SIZE;
    return true;
}
/**
 * @brief adding the symbol to the dynamic buffer
 */
static bool string_append(DynamicBuffer* buffer, char symbol) {
    if (buffer->length + 1 >=
        buffer->capacity) { // if our buffer becoming bigger than capacity of it
        char*
            copy; // to avoid memory leak, because if we are doing realloc without it- in case of
                  // failed realloc We lose our previous memory block and cannot clear it with free
        copy = realloc(buffer->data,
                       buffer->capacity *
                           2); // we're doubling its size, since that's the best way to increase
        if (copy == NULL) {
            return false;
        }
        buffer->data = copy;
        buffer->capacity *= 2; // increasing the capacity
    }
    buffer->data[buffer->length] = symbol; // adding the symbol to buffer
    buffer->length++;                      // increasing the lenght
    buffer->data[buffer->length] = '\0';   // terminating symbol at the and
    return true;
}
/**
 * @brief clearing the string
 */
static void string_clear(DynamicBuffer* buffer) {
    buffer->length = 0;
    buffer->data[buffer->length] = '\0'; // termining symbol at the start
}
/**
 * @brief free up memory
 */
void string_free(DynamicBuffer* buffer) {
    buffer->capacity = 0;
    string_clear(buffer);
    free(buffer->data);
}
void scanner_init(Scanner* scanner, FILE* file) {
    scanner->file = file;
    scanner->line = 1;
    scanner->column = 1;
    string_init(scanner->data);
}
void get_next_token(Token* token, Scanner* scanner_context, EOLRule eol_rule) {
    string_clear(scanner_context->data);

    States current_state = STATE_START;
    char ch;
    while (1) {
        ch = next_char(scanner_context);
        switch (current_state) {
        case STATE_START:
            token->line = scanner_context->line;
            token->column = scanner_context->column;
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
                continue;
            }
            if (ch == EOF) {
                token->type = TOKEN_EOF;
                return;
            }
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_') {
                current_state = STATE_ID;
                string_append(scanner_context->data, ch);
            }
            if (ch == '_') {
                current_state = STATE_UNDERLINE;
                string_append(scanner_context->data, ch);
            }
            if (ch >= '0' && ch <= '9') {
                current_state = STATE_INT;
                string_append(scanner_context->data, ch);
            }
            if (ch == '+') {
                token->type = TOKEN_PLUS;
                token->buffer = scanner_context->data->data;
                return;
            }
            if (ch == '-') {
                token->type = TOKEN_MINUS;
                token->buffer = scanner_context->data->data;
                return;
            }
            if (ch == '+') {
                token->type = TOKEN_MUL;
                token->buffer = scanner_context->data->data;
                return;
            }
            if (ch == '/') {
                current_state = STATE_SLASH;
                string_append(scanner_context->data, ch);
            }
            if (ch == '=') {
                current_state = STATE_EQ;
                string_append(scanner_context->data, ch);
            }
            if (ch == '!') {
                current_state = STATE_NOT_EQ;
                string_append(scanner_context->data, ch);
            }
        case STATE_ID:
        case STATE_UNDERLINE:
        case STATE_INT:
        case STATE_FLOAT:
        case STATE_EXPONENT_START:
        case STATE_EXPONENT_DIGIT:
        case STATE_EXPONENT_SIGN:
        case STATE_LESS:
        case STATE_GREATER:
        case STATE_EQ:
        case STATE_NOT_EQ:
        case STATE_SLASH:
        case STATE_STRING:
        case STATE_COMMENT_LINE:
        case STATE_COMMENT_BLOCK:
            break;
        }
    }
}