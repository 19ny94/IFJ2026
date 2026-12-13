/**
 * @file scanner.c
 * @brief Implementation file of scanner
 * @details This module reads the input stream of characters and converts
 *         it into a sequence of lexemes (tokens). Its operation is based on
 *         a deterministic finite automaton (DFA) that recognizes keywords,
 *         identifiers, numeric and string literals, as well as operators.
 *
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-26
 */
#include "scanner.h"
#include "adt-stack.h"
#include "error.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Fills the token with the current lexeme and given type
 * @details Token buffer points to the scanner buffer, trailing comma flag
 *          is copied from the scanner context.
 * @param token - output token
 * @param scanner - scanner context
 * @param token_type - type of the token
 */
static void scanner_to_token(Token* token, Scanner* scanner, TokenTypes token_type) {
    token->type = token_type;
    token->buffer = scanner->buffer.data;
    token->trailing_comma = scanner->ends_trailing_comma;
}

/* --- Functions for handling indentation, to make the code more readable --- */

/**
 * @brief Returns the indentation level on top of the indentation stack
 * @param scanner - scanner context
 * @return indentation level on top of the stack
 */
static int top_indent(Scanner* scanner) { return get_stack_top(scanner->indent_stack).type.indent; }

/**
 * @brief Pushes a new indentation level on the indentation stack
 * @details The stack element is a generic cell (SData), so we create
 *          the cell and set its properties first.
 * @param scanner - scanner context
 * @param level - indentation level to push
 */
static void push_indent(Scanner* scanner, int level) {
    SData element;
    element.symbol = S_INDENT;
    element.type.indent = level;
    push_stack(scanner->indent_stack, element);
}

/**
 * @brief Pops indentation levels while the given level is less than the stack top
 * @details Every popped level is counted in dedents_num, so the scanner
 *          can return the same number of DEDENT tokens.
 * @param scanner - scanner context
 * @param level - indentation level of the current line
 * @return ERR_OK - if success
 *         ERR_LEXICAL - if the level does not match any previous indentation level
 */
static ErrorCode pop_indent(Scanner* scanner, int level) {
    while (level < top_indent(scanner)) {
        scanner->dedents_num++;
        pop_stack(scanner->indent_stack);
    }
    if (level != top_indent(scanner)) {
        return error_report(ERR_LEXICAL, scanner->line, scanner->column);
    }
    return ERR_OK;
}

/**
 * @brief Returns one of the pending DEDENT tokens
 * @details If dedents_num is not zero, fills the token as TOKEN_DEDENT
 *          and decrements dedents_num.
 * @param token - output token
 * @param scanner - scanner context
 * @return always ERR_OK
 */
static ErrorCode send_dedent(Token* token, Scanner* scanner) {

    if (scanner->dedents_num != 0) {
        scanner_to_token(token, scanner, TOKEN_DEDENT);
        scanner->dedents_num--;
    }
    return ERR_OK;
}

/* Table of keywords (documented in scanner.h) */
const Keyword keyword_def[] = {
    {"def", TOKEN_DEF},       {"do", TOKEN_DO},         {"Double", TOKEN_DOUBLE}, {"else", TOKEN_ELSE},
    {"if", TOKEN_IF},         {"import", TOKEN_IMPORT}, {"Int", TOKEN_INT},       {"return", TOKEN_RETURN},
    {"String", TOKEN_STRING}, {"then", TOKEN_THEN},     {"Unit", TOKEN_UNIT},     {"val", TOKEN_VAL},
    {"var", TOKEN_VAR},       {"while", TOKEN_WHILE},
};

/**
 * @brief Sets the token type to a keyword type if the token text is a keyword
 * @details The token is first marked as TOKEN_ID. If its text matches
 *          one of the keywords in keyword_def, the type is changed to that keyword.
 * @param token - token read in identifier state, buffer must be null-terminated
 */
static void is_keyword(Token* token) {

    token->type = TOKEN_ID;
    int keywords_count = sizeof(keyword_def) / sizeof(keyword_def[0]);
    /* If matches - token is keyword*/
    for (int i = 0; i < keywords_count; i++) {
        /* Compare with keyword list*/
        if (strcmp(keyword_def[i].keyword, token->buffer) == 0) {
            /* If matched -> change token type to corresponding keyword_type */
            token->type = keyword_def[i].token;
            break;
        }
    }
}

/**
 * @brief Reads the next character from the source file
 * @details Updates line and column: tab counts as 4 columns,
 *          newline moves to the next line, carriage return resets the column.
 * @param scanner - scanner context
 * @return read character or EOF
 */
static int next_char(Scanner* scanner) {
    int ch = fgetc(scanner->file); // reading next char in file
    if (ch == EOF)
        return ch; // on EOF just return it without changing column or line
    switch (ch) {
    case '\t':                // tab
        scanner->column += 4; // tab counts as 4 spaces
        break;

    case '\n':               // newline
        scanner->line++;     // next line
        scanner->column = 1; // first symbol of line
        break;

    case '\r':
        scanner->column = 1; // return to the first symbol
        break;

    default:
        scanner->column += 1; // any other character
        break;
    }
    return ch; // return the read character
}
/**
 * @brief Returns a character back to the source file
 * @details Restores line and column changed by next_char(). EOF is ignored.
 * @param scanner - scanner context
 * @param ch - character to return
 */
static void prev_char(Scanner* scanner, int ch) {
    if (ch == EOF) {
        return;
    }
    ungetc(ch, scanner->file); // roll back
    if (ch == '\t') {
        scanner->column -= 4; // tab counts as 4 spaces
    } else if (ch == '\n') {
        scanner->line--;
        scanner->column--;
    } else {
        scanner->column -= 1; // any other character
    }
}
/**
 * @brief Initializes the dynamic buffer with MIN_BUFFER_SIZE capacity
 * @param buffer - buffer to initialize
 * @return true on success, false on allocation failure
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
 * @brief Appends a character to the dynamic buffer
 * @details If the buffer is full, its capacity is doubled.
 * @param buffer - dynamic buffer
 * @param symbol - character to append
 * @return true on success, false on allocation failure
 */
static bool string_append(DynamicBuffer* buffer, char symbol) {
    if (buffer->length + 1 >= buffer->capacity) { // if the buffer is full
        char* copy; // temporary pointer to avoid a memory leak: if realloc fails and we assign
                    // its result directly, we lose the old memory block and cannot free it
        copy = realloc(buffer->data,
                       buffer->capacity * 2); // double the size
        if (copy == NULL) {
            return false;
        }
        buffer->data = copy;
        buffer->capacity *= 2; // increasing the capacity
    }
    buffer->data[buffer->length] = symbol; // adding the symbol to buffer
    buffer->length++;                      // increasing the length
    buffer->data[buffer->length] = '\0';   // terminating symbol at the end
    return true;
}
/**
 * @brief Clears the content of the dynamic buffer
 * @details Allocated memory is kept for further use.
 * @param buffer - dynamic buffer
 */
static void string_clear(DynamicBuffer* buffer) {
    if (buffer == NULL) {
        return;
    }

    if (buffer->data != NULL) {
        buffer->length = 0;
        buffer->data[0] = '\0'; // terminating symbol at the start
    }
}
/**
 * @brief Frees the memory of the dynamic buffer
 * @param buffer - dynamic buffer
 * @return false if buffer is NULL, otherwise true
 */
static bool string_free(DynamicBuffer* buffer) {
    if (buffer == NULL) {
        return false;
    }
    free(buffer->data);
    buffer->data = NULL;
    buffer->length = 0;
    return true;
}

/* Scanner destructor (documented in scanner.h) */
void scanner_free(Scanner* scanner) {
    if (scanner == NULL) {
        return;
    }
    if (scanner->file != NULL) {
        fclose(scanner->file);
        scanner->file = NULL;
    }
    if (scanner->indent_stack != NULL) {
        free(scanner->indent_stack);
        scanner->indent_stack = NULL;
    }
    string_free(&scanner->buffer);
}

/* Scanner initialization (documented in scanner.h) */
ErrorCode scanner_init(Scanner* scanner, FILE* file) {
    scanner->file = file;
    scanner->line = 1;
    scanner->column = 1;
    scanner->start_of_line = true;
    scanner->dedents_num = 0;
    scanner->inside_parentheses = 0;
    scanner->ends_trailing_comma = false;
    scanner->comment_with_eol = false;
    scanner->indent_stack = malloc(sizeof(ADTStack));
    if (scanner->indent_stack == NULL) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }

    init_stack(scanner->indent_stack);
    /* Push start level on stack */
    push_indent(scanner, 0);

    if (!string_init(&scanner->buffer)) {
        return error_report(ERR_INTERNAL, NO_POS, NO_POS);
    }
    scanner->comment_depth = 0;
    return ERR_OK;
}

/**
 * @brief Checks indentation at the start of a line and emits INDENT/DEDENT if needed
 * @details Tab at the start of a line is an error. Inside parentheses the indentation
 *          must be greater than the current level, but no tokens are emitted.
 * @param token - output token (filled only if a token was emitted)
 * @param scanner - scanner context
 * @param whitespaces - number of spaces at the start of the line
 * @param tab_start_line - the line starts with a tab
 * @param[out] token_emitted - set to true if INDENT or DEDENT was written to token
 * @return ERR_OK - if success
 *         ERR_LEXICAL - bad indentation
 */
static ErrorCode check_and_handle_indent(Token* token, Scanner* scanner, int whitespaces, bool tab_start_line,
                                         bool* token_emitted) {
    *token_emitted = false;
    scanner->start_of_line = false;

    // 1. Tab on the start of line
    if (tab_start_line) {
        return error_report(ERR_LEXICAL, scanner->line, scanner->column);
    }

    // 2. Inside parentheses: indentation must be greater than base level, but NO tokens emitted
    if (scanner->inside_parentheses != 0) {
        if (whitespaces <= top_indent(scanner)) {
            return error_report(ERR_LEXICAL, scanner->line, scanner->column);
        }
        return ERR_OK;
    }

    // 3. New block (INDENT)
    if (whitespaces > top_indent(scanner)) {
        push_indent(scanner, whitespaces);
        scanner_to_token(token, scanner, TOKEN_INDENT);
        *token_emitted = true;
        return ERR_OK;
    }

    // 4. End of block(s) (DEDENT)
    if (whitespaces < top_indent(scanner)) {
        if (pop_indent(scanner, whitespaces) == ERR_LEXICAL) {
            return ERR_LEXICAL;
        }
        scanner_to_token(token, scanner, TOKEN_DEDENT);
        scanner->dedents_num--;
        *token_emitted = true;
        return ERR_OK;
    }

    // whitespaces == top_indent, normal code on same level
    return ERR_OK;
}

/* Scanner automat (documented in scanner.h) */
ErrorCode get_next_token(Token* token, Scanner* scanner_context) {
    string_clear(&scanner_context->buffer); // clearing dynamic buffer before using

    States current_state = STATE_START; // from the start state
    /* int, because EOF cannot be reliably stored in char */
    int ch;
    int whitespaces = 0;         // number of spaces from the line start
    bool in_indent = true;       // we are in the indentation at the line start
    bool tab_start_line = false; // the line starts with a tab
    /* Trailing comma is handled in one loop:
     * first we get EOL, which is a whitespace inside parentheses, and set ends_trailing_comma to true.
     * If we get a whitespace, we continue the loop.
     * If the loop ends with ')', the trailing comma is handled successfully.
     * If we get another argument or parameter, we start the loop
     * from the beginning and ends_trailing_comma becomes false */
    scanner_context->ends_trailing_comma = false;
    /* Send pending DEDENT token */
    if (scanner_context->dedents_num != 0) {
        send_dedent(token, scanner_context);
        return ERR_OK;
    }

    while (1) {
        ch = next_char(scanner_context); // reading next symbol in the file
        switch (current_state) {
        case STATE_START:                            // start state
            token->line = scanner_context->line;     // saving the line number
            token->column = scanner_context->column; // saving the column number before reading the lexeme

            /* Remember a tab at the line start */
            if (ch == '\t' && scanner_context->start_of_line) {
                tab_start_line = true;
                break;
            }

            /* For indentation we count only spaces from the line start */
            if (ch == ' ' && scanner_context->start_of_line == true && in_indent) {
                whitespaces++;
                break;
            }

            // because we have to show the mistake on the start of it
            else if (ch == ' ' || ch == '\t' || ch == '\r') { // they are processed in next_char(), so here
                                                              // we just skip them
                break;
            }

            if (ch == '\n') {
                /* Reset our counting and bool variables */
                whitespaces = 0;
                tab_start_line = false;
                in_indent = true; // new line - new indentation
                if (scanner_context->start_of_line) {
                    /* empty line - skip it, no EOL */
                    break;
                }

                /* We got EOL - so we read from the very start of the line */
                scanner_context->start_of_line = true;

                /* EOL can be anywhere inside parentheses,
                 * so we just don't send it.
                 * The specification also says that
                 * LF inside parentheses is a whitespace */
                if (scanner_context->inside_parentheses > 0) {
                    /* Flag that EOL was read inside parentheses (possible trailing comma) */
                    scanner_context->ends_trailing_comma = true;
                    break;
                }

                /* After handling all special cases we can send the EOL token */
                scanner_to_token(token, scanner_context, TOKEN_EOL);
                return ERR_OK;
            }

            if (ch == EOF) {
                /* Parser expects that every line ends with EOL.
                 * The specification says that the program doesn't have to end with LF,
                 * so we send EOL here, otherwise the parser
                 * would report a syntax error.
                 */
                if (!scanner_context->start_of_line) {
                    scanner_context->start_of_line = true;
                    scanner_to_token(token, scanner_context, TOKEN_EOL);
                    return ERR_OK;
                }

                /* Program ends here, so the indentation level is 0.
                 * We don't need to roll back the character, because
                 * in any case the scanner will send only EOF */
                pop_indent(scanner_context, 0);
                /* While dedents left - send them all */
                if (scanner_context->dedents_num != 0) {
                    send_dedent(token, scanner_context);
                    return ERR_OK;
                }
                token->type = TOKEN_EOF; // returning EOF
                return ERR_OK;
            }

            if (scanner_context->start_of_line == true) {
                if (ch == '/') {       // it can be a comment, so we need to check the next character
                    in_indent = false; // indentation at the line start ended
                    string_append(&scanner_context->buffer, ch);
                    current_state = STATE_SLASH;
                    break;
                }

                bool token_emitted = false;
                ErrorCode err =
                    check_and_handle_indent(token, scanner_context, whitespaces, tab_start_line, &token_emitted);
                if (err != ERR_OK) {
                    return err;
                }

                if (token_emitted) {
                    // roll back our ch, because we are returning INDENT/DEDENT
                    // and this symbol we will process at next get_next_token()
                    prev_char(scanner_context, ch);
                    return ERR_OK;
                }
            }

            string_append(&scanner_context->buffer, ch); // saving the symbol
            switch (ch) {
            case '+':
                scanner_to_token(token, scanner_context, TOKEN_PLUS);
                return ERR_OK;
            case '-':
                scanner_to_token(token, scanner_context, TOKEN_MINUS);
                return ERR_OK;
            case '*':
                scanner_to_token(token, scanner_context, TOKEN_MUL);
                return ERR_OK;
            case '/':
                current_state = STATE_SLASH; // it can be division or a comment
                break;
            case '0':
                current_state = STATE_ZERO;
                break;
            case '(':
                /* Increment parentheses depth */
                scanner_context->inside_parentheses++;
                scanner_to_token(token, scanner_context, TOKEN_LPAREN);
                return ERR_OK;
            case ')':
                scanner_to_token(token, scanner_context, TOKEN_RPAREN);
                /* Decrement parentheses depth */
                if (scanner_context->inside_parentheses > 0) {
                    scanner_context->inside_parentheses--;
                }
                return ERR_OK;
            case '>':
                current_state = STATE_GREATER;
                break;
            case '<':
                current_state = STATE_LESS;
                break;
            case ';':
                scanner_to_token(token, scanner_context, TOKEN_SEMICOLON);
                return ERR_OK;
            case ':':
                scanner_to_token(token, scanner_context, TOKEN_COLON);
                return ERR_OK;
            case ',':
                scanner_to_token(token, scanner_context, TOKEN_COMMA);
                return ERR_OK;
            case '_':
                current_state = STATE_UNDERLINE_ID;
                break;
            case '!':
                current_state = STATE_NOT_EQ;
                break;
            case '=':
                current_state = STATE_EQ;
                break;
            case '@':
                current_state = STATE_MAIN;
                break;
            case '.':
                current_state = STATE_DOT;
                break;
            case '"':
                /* Clear the buffer, because it contains the quote,
                 * but we need only the value inside the quotes */
                string_clear(&scanner_context->buffer);
                current_state = STATE_STRING_QUOTE_1;
                break;
            default:
                if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) { // allowed first characters of id
                    current_state = STATE_ID;                               // going to id state
                } else if (ch >= '1' && ch <= '9') {                        // non-zero digit
                    current_state = STATE_INT;                              // going to int state
                } else {
                    return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
                }
                break;
            }
            break;
        case STATE_MAIN:
            if (ch == 'm') {
                current_state = STATE_MAIN_2;
                APPEND_CHAR(scanner_context, ch);
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_MAIN_2:
            if (ch == 'a') {
                current_state = STATE_MAIN_3;
                APPEND_CHAR(scanner_context, ch);
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_MAIN_3:
            if (ch == 'i') {
                current_state = STATE_MAIN_4;
                APPEND_CHAR(scanner_context, ch);
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_MAIN_4:
            if (ch == 'n') {
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_MAIN);
                return ERR_OK;
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_ID: // identifier state
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_' ||
                (ch >= '0' && ch <= '9')) { // allowed characters - keep them
                APPEND_CHAR(scanner_context, ch);
            } else { // not an id character - roll back, check if it is a keyword
                     // and return the token
                prev_char(scanner_context, ch);
                token->buffer = scanner_context->buffer.data;
                is_keyword(token); // check if it is a keyword
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_ID: // id can't consist only of underscores ("__"), it must contain
                                 // a letter or a digit, that's why this state exists
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) { // letter or digit
                APPEND_CHAR(scanner_context, ch);                                                   // adding to buffer
                current_state = STATE_ID; // going to normal id state
            } else if (ch == '_') {       // still no letter or digit
                APPEND_CHAR(scanner_context, ch);
            } else { // not an id character
                return error_report(ERR_LEXICAL, scanner_context->line,
                                    scanner_context->column); // lexical error
            }
            break;
        case STATE_ZERO:
            if (ch == '.') {
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_DOT_CHECK;
            } else if (ch == 'e' || ch == 'E') {
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_EXPONENT_START;
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix (not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else if ((ch >= '0' && ch <= '9') || ch == '_') {
                /* According to specification: non-zero literal can't start with a zero */
                return error_report(ERR_LEXICAL, scanner_context->line,
                                    scanner_context->column); // lexical error
            } else {
                prev_char(scanner_context, ch); // roll back
                scanner_to_token(token, scanner_context, TOKEN_INT_NUMBER);
                return ERR_OK;
            }
            break;
        case STATE_INT:                           // integer state
            if (ch >= '0' && ch <= '9') {         // digit - continue
                APPEND_CHAR(scanner_context, ch); // and add it to the buffer
            } else if (ch == '_') {
                current_state = STATE_UNDERLINE_INT; // check that the next character is a digit
            } else if (ch == '.') {
                current_state = STATE_DOT_CHECK; // going to double state
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == 'E' || ch == 'e') {
                current_state = STATE_EXPONENT_START; // exponent state
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix (not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else {                            // not an int character
                prev_char(scanner_context, ch); // roll back
                scanner_to_token(token, scanner_context, TOKEN_INT_NUMBER);
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_INT:         // checks that int is not like 1__000 or 1_
            if (ch >= '0' && ch <= '9') { // digit - return to int state
                current_state = STATE_INT;
                APPEND_CHAR(scanner_context, ch);
            } else { // otherwise error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_DOT:                   // '.' - double value or dot token
            if (ch >= '0' && ch <= '9') { // double value
                current_state = STATE_DOUBLE;
                APPEND_CHAR(scanner_context, ch);
            } else { // or dot token
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOT);
                return ERR_OK;
            }
            break;
        case STATE_DOT_CHECK:
            if (ch >= '0' && ch <= '9') {
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_DOUBLE;
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_DOUBLE:                // double state
            if (ch >= '0' && ch <= '9') { // digit - save it and continue
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == 'd' || ch == 'D') { // this suffix can be only at the end of a double
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            } else if (ch == 'E' || ch == 'e') { // going to exponent state
                current_state = STATE_EXPONENT_START;
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == '_') {
                current_state = STATE_UNDERLINE_DOUBLE;
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix (not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else {
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_DOUBLE:      // checks that double is not like 1.000__000
            if (ch >= '0' && ch <= '9') { // if its normal number - we are fine
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_DOUBLE;
            } else { // otherwise error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_EXPONENT_START:                   // exponent start: sign or digit
            if (ch == '+' || ch == '-') {            // exponent with sign
                current_state = STATE_EXPONENT_SIGN; // going to exponent sign state
                APPEND_CHAR(scanner_context, ch);
            } else if (ch >= '0' && ch <= '9') { // exponent without sign
                current_state = STATE_EXPONENT_DIGIT;
                APPEND_CHAR(scanner_context, ch);
            } else { // otherwise error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_EXPONENT_DIGIT:        // exponent digits
            if (ch >= '0' && ch <= '9') { // digit
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == '_') { // check underscores
                current_state = STATE_UNDERLINE_EXPONENT;
            } else if (ch == 'd' || ch == 'D') { // double suffix
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix (not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else { // not a double character
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            }
            break;

        case STATE_EXPONENT_SIGN: // after the sign there must be a digit,
                                  // otherwise error
            if (ch >= '0' && ch <= '9') {
                current_state = STATE_EXPONENT_DIGIT;
                APPEND_CHAR(scanner_context, ch);
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_UNDERLINE_EXPONENT:
            if (ch >= '0' && ch <= '9') { // if its normal number - we are fine
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_EXPONENT_DIGIT;
            } else { // otherwise error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_BAD_SUFFIX:
            return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
        case STATE_LESS:
            if (ch == '=') { // less or equal
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_LESS_EQUAL);
                return ERR_OK;
            } else { // or just less
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_LESS);
                return ERR_OK;
            }
            break;

        case STATE_GREATER:
            if (ch == '=') { // greater or equal
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_GREATER_EQUAL);
                return ERR_OK;
            } else { // or just greater
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_GREATER);
                return ERR_OK;
            }
            break;

        case STATE_EQ:
            if (ch == '=') { // equality operator
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_EQ);
                return ERR_OK;
            } else { // or just assign
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_ASSIGN);
                return ERR_OK;
            }
            break;

        case STATE_NOT_EQ:
            if (ch == '=') { // '!' can be only part of '!='
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_NEQ);
                return ERR_OK;
            } else { // otherwise error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_SLASH:
            if (ch == '*') { // start of a block comment
                current_state = STATE_COMMENT_BLOCK_STAR;
                APPEND_CHAR(scanner_context, ch);
                if (scanner_context->comment_depth == 0) {
                    /* New comment starts, no newline inside it yet */
                    scanner_context->comment_with_eol = false;
                }
                scanner_context->comment_depth++;
            } else if (ch == '/') { // start of a line comment
                current_state = STATE_COMMENT_LINE;
                APPEND_CHAR(scanner_context, ch);
            } else {                            // division
                prev_char(scanner_context, ch); // returning char after '/' back to stream

                if (scanner_context->start_of_line) { // if '/' was the first token on the line
                    bool token_emitted = false;
                    ErrorCode err =
                        check_and_handle_indent(token, scanner_context, whitespaces, tab_start_line, &token_emitted);
                    if (err != ERR_OK) {
                        return err;
                    }

                    if (token_emitted) {
                        // INDENT/DEDENT was emitted, so we must not lose the '/' itself:
                        // roll it back too
                        prev_char(scanner_context, '/');
                        return ERR_OK;
                    }
                }

                scanner_to_token(token, scanner_context, TOKEN_SLASH);
                return ERR_OK;
            }
            break;

        case STATE_STRING_QUOTE_1:         // we read '"', it can be a one-line string or a multi-line
                                           // string
            if (ch == '\n' || ch == EOF) { // newline or EOF inside a one-line string is an error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            if (ch == '"') { // second double quote
                current_state = STATE_STRING_QUOTE_2;
            } else if (ch == '\\') {
                current_state = STATE_STRING_ESCAPE;
            } else { // add it to the buffer and go to string state
                current_state = STATE_STRING;
                APPEND_CHAR(scanner_context, ch);
            }
            break;

        case STATE_STRING:
            if (ch == '"') { // end of string
                scanner_to_token(token, scanner_context, TOKEN_STRING_LITERAL);
                return ERR_OK;
            } else if (ch == '\n' || ch == EOF) { // newline or EOF inside a one-line string is an error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else if (ch == '\\') { // escape sequence
                current_state = STATE_STRING_ESCAPE;
            } else { // add it to the buffer
                APPEND_CHAR(scanner_context, ch);
            }
            break;
        case STATE_STRING_ESCAPE:
            if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            switch (ch) {
            case '"':
                APPEND_CHAR(scanner_context, '\"');
                current_state = STATE_STRING;
                break;
            case '\\':
                APPEND_CHAR(scanner_context, '\\');
                current_state = STATE_STRING;
                break;
            case 'n':
                APPEND_CHAR(scanner_context, '\n');
                current_state = STATE_STRING;
                break;
            case 't':
                APPEND_CHAR(scanner_context, '\t');
                current_state = STATE_STRING;
                break;
            case 'r':
                APPEND_CHAR(scanner_context, '\r');
                current_state = STATE_STRING;
                break;
            default: // unknown escape sequence
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_STRING_QUOTE_2: // we read '""', it can be an empty string or the start of
                                   // a multi-line string
            if (ch == '"') {       // multi-line string starts
                current_state = STATE_STRING_MULTI;
            } else { // empty string
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_STRING_LITERAL);
                return ERR_OK;
            }
            break;

        case STATE_STRING_MULTI: // inside a multi-line string """
            if (ch == '"') {     // maybe the end of the string
                current_state = STATE_STRING_MULTI_END;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else {
                APPEND_CHAR(scanner_context, ch); // add the character to the buffer
            }
            break;

        case STATE_STRING_MULTI_END: // """ ... " - we can continue closing the string
                                     // or go back inside it
            if (ch == '"') {
                current_state = STATE_STRING_MULTI_END_2;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else { // not the end of the string
                /* Save the " that was read before */
                APPEND_CHAR(scanner_context, '"');
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_STRING_MULTI;
            }
            break;

        case STATE_STRING_MULTI_END_2: // """ ... "" - we can close the string
                                       // or go back inside it
            if (ch == '"') {
                scanner_to_token(token, scanner_context, TOKEN_STRING_LITERAL);
                return ERR_OK;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else {
                /* Next character is not ", so save the two " read before */
                APPEND_CHAR(scanner_context, '"');
                APPEND_CHAR(scanner_context, '"');
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_STRING_MULTI;
            }
            break;

        case STATE_COMMENT_LINE: // skip everything until the end of the line
            if (ch == '\n' || ch == EOF) {
                string_clear(&scanner_context->buffer);

                /* If the line contains only a comment - ignore the line */
                if (scanner_context->start_of_line) {
                    whitespaces = 0;
                    tab_start_line = false;
                    in_indent = true;
                    // start_of_line remains true
                    if (ch == EOF) {
                        prev_char(scanner_context, ch);
                    }
                    current_state = STATE_START;
                    break;
                }

                /* If there was some code - roll back EOL or EOF, so it is sent from the start state */
                prev_char(scanner_context, ch);
                current_state = STATE_START;
            }
            break;

        case STATE_COMMENT_BLOCK_STAR: // inside a block comment, waiting for
                                       // the closing '*'
            if (ch == '\n') {
                whitespaces = 0;
                in_indent = true; // new line, so we are in the indentation again
                scanner_context->comment_with_eol = true;
            }
            if (ch == '*') {
                current_state = STATE_COMMENT_BLOCK; // maybe the end of the comment
            } else if (ch == '/') {
                current_state = STATE_BLOCK_INSIDE_BLOCK;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_BLOCK_INSIDE_BLOCK:
            if (ch == '*') { // nested block comment starts
                scanner_context->comment_depth++;
                current_state = STATE_COMMENT_BLOCK_STAR;
            } else if (ch == '/') {
                // stay in STATE_BLOCK_INSIDE_BLOCK because another slash was read (e.g. //*)
                break;
            } else if (ch == '\n') {
                /* '\n' right after '/' inside comment (line of comment ends with '/'):
                 * the newline is read in this state, not in STATE_COMMENT_BLOCK_STAR,
                 * so we must mark it here and reset indentation counters */
                scanner_context->comment_with_eol = true;
                whitespaces = 0;
                in_indent = true;
                current_state = STATE_COMMENT_BLOCK_STAR;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else {
                current_state = STATE_COMMENT_BLOCK_STAR;
            }
            break;
        case STATE_COMMENT_BLOCK: // '*' was read, waiting for '/'
            if (ch == '/') {
                string_clear(&scanner_context->buffer); // end of the comment, clear
                                                        // the buffer
                scanner_context->comment_depth--;
                /* We are still inside a comment block */
                if (scanner_context->comment_depth > 0) {
                    current_state = STATE_COMMENT_BLOCK_STAR;
                    /* Condition of the next branch:
                     * scanner_context->comment_depth == 0 - we are at the end of the comment block
                     * scanner_context->comment_with_eol == true - we got a newline inside the comment
                     * scanner_context->inside_parentheses == 0 - inside parentheses EOL is a whitespace
                     * !scanner_context->start_of_line - we send EOL only when the comment breaks a line of code.
                     * For example:
                     *
                     * we don't send EOL here:                            But here:
                     *  def foo() =                                     def foo() =
                     *  /-* comment                                         var x = 1 + /-* comment
                     *   EOL in comment *-/                                     EOL on comment*-/ 2
                     *    var x = 1
                     *
                     */
                } else if (scanner_context->comment_depth == 0 && scanner_context->comment_with_eol == true &&
                           scanner_context->inside_parentheses == 0 && !scanner_context->start_of_line) {
                    /* Send EOL - the next character is at the start of a line */
                    scanner_context->start_of_line = true;
                    scanner_to_token(token, scanner_context, TOKEN_EOL);
                    return ERR_OK;
                } else {
                    current_state = STATE_START; // going to start state
                }
            } else if (ch == '*') {
                break;
            } else if (ch == '\n') {
                /* Newline after '*': the comment has more lines,
                 * go back inside the comment */
                whitespaces = 0;
                in_indent = true;
                scanner_context->comment_with_eol = true;
                current_state = STATE_COMMENT_BLOCK_STAR;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else {
                current_state = STATE_COMMENT_BLOCK_STAR; // not the end, wait for
                                                          // the closing '*' again
            }
            break;

        default: // additional safety
            return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
        }
    }
}
