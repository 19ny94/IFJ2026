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
#include "adt-stack.h"
#include "error.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief rollback function
 */
static void prev_char(Scanner* scanner, int ch) {
    ungetc(ch, scanner->file); // rolling back
    if (ch == '\t') {
        scanner->column -= 4; // normally 4 spaces
    }
    scanner->column -= 1; // every other example
}

static void scanner_to_token(Token* token, Scanner* scanner, TokenTypes TOKEN) {
    token->type = TOKEN;
    token->buffer = scanner->buffer->data;
}

/**
 * @britf function that
 * @param Token* token - output token(change it by pointer)
 * @param Scanner* scanner - scanner structure(include stack of indentations, dedent_num etc.)
 * @param int whitespaces - number of whitespaces to compare(was counting since start of line)
 *
 * @return return ERROR_CODE: ERR_INTERNAL(99) in allocation error case
 *                            ERR_OK if success
 */
static ERROR_CODE indent_handle(Token* token, Scanner* scanner, int whitespaces) {
    scanner->start_of_line = false;

    /* if num of spaces is equal - there no indention*/
    if (whitespaces == Get_stack_top(scanner->indent_stack).type.indent) {
        return ERR_OK;

    } else if (whitespaces > Get_stack_top(scanner->indent_stack).type.indent) {
        /* Create stack-cell structure to push */
        SData indent_num;
        indent_num.symbol = S_INDENT;
        indent_num.type.indent = whitespaces;
        Push_stack(scanner->indent_stack, indent_num);
        /* Put token type to token*/
        scanner_to_token(token, scanner, TOKEN_INDENT);
    } else if (whitespaces < Get_stack_top(scanner->indent_stack).type.indent) {
        while ( whitespaces < Get_stack_top(scanner->indent_stack).type.indent){
            scanner->dedents_num++;
            Pop_stack(scanner->indent_stack);
        }
        /* Unexpected indentation
         * When we do indentation by 2 spaces, we expected, that somewhere in future we do dedentation by 2 spaces
         * It must be behaviour as a waterfall, even though it not really gentle
         */
        if(whitespaces != Get_stack_top(scanner->indent_stack).type.indent){ return ERR_LEXICAL;}
    }
    return ERR_OK;
}

void is_keyword(Token* token) {
    for (int i = 0; i < KEYWORD_NUM; i++) {
        /* Compare with keyword list*/
        if (strcmp(keyword_def[i].keyword, token->buffer) == 0) {
            /* If matched -> change token type to corresponding keyword_type */
            token->type = keyword_def[i].token;
        }
    }
    /* If no matches - token is identificator*/
    token->type = TOKEN_ID;
}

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
 * @brief dynamic buffer initialization function
 */
static bool string_init(DynamicBuffer* buffer) {
    buffer->data = malloc(MIN_BUFFER_SIZE);
    if (buffer->data == NULL) { // if malloc fails
        error_report(ERR_INTERNAL, NO_POS, NO_POS);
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
    if (buffer->length + 1 >= buffer->capacity) { // if our buffer becoming bigger than capacity of it
        char* copy; // to avoid memory leak, because if we are doing realloc without it- in case of
                    // failed realloc We lose our previous memory block and cannot clear it with free
        copy = realloc(buffer->data,
                       buffer->capacity * 2); // we're doubling its size, since that's the best way to increase
        if (copy == NULL) {
            error_report(ERR_INTERNAL, NO_POS, NO_POS);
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
    if (buffer == NULL) {
        return;
    }

    if (buffer->data != NULL) {
        buffer->length = 0;
        buffer->data[0] = '\0'; // termining symbol at the start
    }
}
/**
 * @brief free up memory
 */
void string_free(DynamicBuffer* buffer) {
    if (buffer == NULL) {
        return;
    }
    free(buffer->data);
    buffer->data = NULL;
    buffer->length = 0;
}

void scanner_free(Scanner* scanner) {
    if (scanner == NULL) {
        return;
    }
    if (scanner->file != NULL) {
        fclose(scanner->file);
        scanner->file = NULL;
    }
    if (scanner->buffer != NULL) {
        string_free(scanner->buffer);
        scanner->buffer = NULL;
    }
    free(scanner->indent_stack);
}
void scanner_init(Scanner* scanner, FILE* file) {
    scanner->file = file;
    scanner->line = 1;
    scanner->column = 1;
    scanner->dedents_num = 0;
    scanner->start_of_line = true;
    string_init(scanner->buffer);
    /* stack for indent_handle*/
    scanner->indent_stack = malloc(sizeof(ADTStack));
    Init_stack(scanner->indent_stack);
}
ERROR_CODE get_next_token(Token* token, Scanner* scanner_context) {
    string_clear(scanner_context->buffer); // clearing dynamic buffer before using

    States current_state = STATE_START; // from the start state
    char ch;
    int whitespaces = 0;
    while (1) {

        /* in function handle_indent we are not able to send sevetal DEDENTS
        * Solution: in function we count number of dedents, and at the start of fms we send
        * TOKEN_DEDENT dedents_num-times*/
        if(scanner_context->dedents_num != 0){
            scanner_to_token(token, scanner_context, TOKEN_DEDENT);
            scanner_context->dedents_num--;
            return ERR_OK;
        }

        ch = next_char(scanner_context); // reading next symbol in the file
        switch (current_state) {
        case STATE_START:                            // at the start state we are
            token->line = scanner_context->line;     // saving the line number
            token->column = scanner_context->column; // saving the column number before reading the lexem,
                                                     // because we have to show the mistake on the start of it

            if (ch == ' ' && scanner_context->start_of_line == true) {
                whitespaces++;
                break;
            }
            if (ch == ' ' || ch == '\t' ||
                ch == '\r') { // we are processing them in "next_char" macros, so here we just skip them
                break;
            }
            if (ch == '\n') {
                scanner_context->start_of_line = true;
                whitespaces = 0;
                break;
            }
            if (ch == EOF) {
                token->type = TOKEN_EOF; // returning EOF
                return ERR_OK;
            }
            if (scanner_context->start_of_line == true) {
                /* TODO: function now compare type of previous token
                 * as idea: change return value of indent_handle function*/
                if (indent_handle(token, scanner_context, whitespaces) == ERR_OK &&
                    (token->type == TOKEN_INDENT || token->type == TOKEN_DEDENT)) {
                    return ERR_OK;
                }
            }
            string_append(scanner_context->buffer, ch);                 // saving the symbol
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) { // allowed start symbols for id
                current_state = STATE_ID;                               // going to id state
            } else if (ch == '_') {                                     // as a start symbol allowed only for id
                current_state = STATE_UNDERLINE_ID;                     // going to id underline start state
            } else if (ch >= '0' && ch <= '9') {                        // if any number
                current_state = STATE_INT;                              // goint to int state
            } else if (ch == '+') {
                /* no need in any of states, we can already send this token
                 * copying data from dynamic buffer of scanner to token returning the plus
                 */
                scanner_to_token(token, scanner_context, TOKEN_PLUS);
                return ERR_OK;
            } else if (ch == '-') {
                /* copying data from dynamic buffer of scanner to token ,returning the minus */
                scanner_to_token(token, scanner_context, TOKEN_MINUS);
                return ERR_OK;
            } else if (ch == '*') {
            } else if (ch == '*') {
                /* copying data from dynamic buffer of scanner to token, returning the mul symbol */
                scanner_to_token(token, scanner_context, TOKEN_MINUS);
                return ERR_OK;
            } else if (ch == '/') {
                current_state = STATE_SLASH; // we have more options what we can do with it
            } else if (ch == '=') {
                current_state = STATE_EQ;
            } else if (ch == '!') {
                current_state = STATE_NOT_EQ;
            } else if (ch == '(') {
                current_state = STATE_LPAREN;
            } else if (ch == ')') {
                scanner_to_token(token, scanner_context, TOKEN_MINUS);
                token->type = TOKEN_RPAREN;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            } else if (ch == '"') {
                current_state = STATE_STRING_QUOTE_1;
            } else if (ch == '.') {
                current_state = STATE_DOT;
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_ID: // we are at ID state
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_' ||
                (ch >= '0' && ch <= '9')) { // if it is something from allowed symbols- we keeping it
                string_append(scanner_context->buffer, ch);
            } else { // if it something not about id- rolling back- checking if it is a keyword -
                     // defining a token and returning
                prev_char(scanner_context, ch);
                token->buffer = scanner_context->buffer->data;
                is_keyword(token); // here we checking if it is the keyword
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_ID: // problem here is that we can't keep id like this: "__", we have
                                 // to have number or letter, thats why this state exists
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                (ch >= '0' && ch <= '9')) {                 // if its an allowed symbol
                string_append(scanner_context->buffer, ch); // adding to buffer
                current_state = STATE_ID;                   // going to normal id state
            }
            if (ch == '_') { // still no number or letter
                string_append(scanner_context->buffer, ch);
            } else { // if it not belong to id state
                return error_report(ERR_LEXICAL, scanner_context->line,
                                    scanner_context->column); // lexical error
            }
            break;

        case STATE_INT:                                     // we are at the state for int
            if (ch >= '0' && ch <= '9') {                   // if its just normal number- continue
                string_append(scanner_context->buffer, ch); // and adding number to buffer
            }
            if (ch == '_') {
                current_state = STATE_UNDERLINE_INT; // going to security check state
                string_append(scanner_context->buffer, ch);
            } else if (ch == '.') {
                current_state = STATE_DOUBLE; // going to double values state
                string_append(scanner_context->buffer, ch);
            } else if (ch == 'E' || ch == 'e') {
                current_state = STATE_EXPONENT_START; // exponencial double state
                string_append(scanner_context->buffer, ch);
            } else {                            // something that don't belong to ing
                prev_char(scanner_context, ch); // rolling back
                token->type = TOKEN_INT_NUMBER;
                token->buffer = scanner_context->buffer->data; // saving data to token
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_INT:         // here we check if we don't have int like 1__000_0
            if (ch >= '0' && ch <= '9') { // if it number- we just return to int state
                string_append(scanner_context->buffer, ch);
                current_state = STATE_INT;
            } else { // if not- error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
        case STATE_DOT:                   // we have two options here
            if (ch >= '0' && ch <= '9') { // its just a double value
                current_state = STATE_DOUBLE;
                string_append(scanner_context->buffer, ch);
            } else { // or just a dot token
                prev_char(scanner_context, ch);
                token->type = TOKEN_DOT;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_DOUBLE:                // state for double states
            if (ch >= '0' && ch <= '9') { // if it normal number- saving and continue reading
                string_append(scanner_context->buffer, ch);
            } else if (ch == 'd' || ch == 'D') { // we can see this symbol only on the end of a double
                token->type = TOKEN_DOUBLE_NUMBER;
                token->buffer = scanner_context->buffer->data; // saving data
                return ERR_OK;
            } else if (ch == 'E' || ch == 'e') { // going to exponencial state
                current_state = STATE_EXPONENT_START;
                string_append(scanner_context->buffer, ch);
            } else {
                prev_char(scanner_context, ch);
                token->type = TOKEN_DOUBLE_NUMBER;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_DOUBLE:      // security state for double, so we don't have 1.000_000___000
            if (ch >= '0' && ch <= '9') { // if its normal number - we are fine
                string_append(scanner_context->buffer, ch);
                current_state = STATE_DOUBLE;
            } else { // we are not fine and returning error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_EXPONENT_START:                   // we have few ways where we can go from exponent
            if (ch == '+' || ch == '-') {            // we have an exponent with sign
                current_state = STATE_EXPONENT_SIGN; // and going to special state
                string_append(scanner_context->buffer, ch);
            }
            if (ch >= '0' && ch <= '9') { // exponent with digits
                current_state = STATE_EXPONENT_DIGIT;
                string_append(scanner_context->buffer, ch);
            } else { // or error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_EXPONENT_DIGIT:        // normal double, but with exponent
            if (ch >= '0' && ch <= '9') { // normal number
                string_append(scanner_context->buffer, ch);
            }
            if (ch == '_') { // going on security state for underlines
                current_state = STATE_UNDERLINE_DOUBLE;
                string_append(scanner_context->buffer, ch);
            } else if (ch == 'd' || ch == 'D') { // end of double
                token->type = TOKEN_DOUBLE_NUMBER;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            } else { // something not from double
                prev_char(scanner_context, ch);
                token->type = TOKEN_DOUBLE_NUMBER;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_EXPONENT_SIGN: // if we are here- we have only one options- read the number. Or
                                  // return a mistake
            if (ch >= '0' && ch <= '9') {
                current_state = STATE_EXPONENT_DIGIT;
                string_append(scanner_context->buffer, ch);
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_LESS:
            if (ch == '=') { // it can also be less or equal
                token->type = TOKEN_LESS_EQUAL;
                string_append(scanner_context->buffer, ch);
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            } else { // or just less
                prev_char(scanner_context, ch);
                token->type = TOKEN_LESS;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_GREATER:
            if (ch == '=') { // it can also be greater or equal
                token->type = TOKEN_GREATER_EQUAL;
                string_append(scanner_context->buffer, ch);
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            } else { // or just greater
                prev_char(scanner_context, ch);
                token->type = TOKEN_LESS;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_EQ:
            if (ch == '=') { // it also can be a logical operator
                token->type = TOKEN_EQ;
                string_append(scanner_context->buffer, ch);
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            } else { // or just assign
                prev_char(scanner_context, ch);
                token->type = TOKEN_ASSIGN;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_NOT_EQ:
            if (ch == '=') { // here we can have only assign.
                token->type = TOKEN_NEQ;
                string_append(scanner_context->buffer, ch);
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            } else { // or a mistake
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_LPAREN:
            if (ch == ')') { // if we see rparen we have this '()' and this is Unit
                token->type = TOKEN_UNIT_VALUE;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            } else { // or just a (
                prev_char(scanner_context, ch);
                token->type = TOKEN_LPAREN;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_SLASH:
            if (ch == '*') { // if it a start of block comment
                current_state = STATE_COMMENT_BLOCK_STAR;
                string_append(scanner_context->buffer, ch);
            }
            if (ch == '/') { // if it a start of line comment
                current_state = STATE_COMMENT_LINE;
                string_append(scanner_context->buffer, ch);
            } else { // if its deviding
                prev_char(scanner_context, ch);
                token->type = TOKEN_SLASH;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_STRING_QUOTE_1: // we are here '"' and it can be a one line string or block
                                   // string
            if (ch == '"') {       // we see secong double quote
                current_state = STATE_STRING_QUOTE_2;
            } else { // adding it to buffer and going to string state
                current_state = STATE_STRING;
                string_append(scanner_context->buffer, ch);
            }
            break;

        case STATE_STRING:
            if (ch == '"') { // string ended
                token->type = TOKEN_STRING;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            if (ch == '\n') { // error, its a one line string
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else { // adding it to buffer if it okay
                string_append(scanner_context->buffer, ch);
            }
            break;

        case STATE_STRING_QUOTE_2: // we are at '""' and it can be an empty string or we can open
                                   // multi line string
            if (ch == '"') {       // we opened multi line string
                current_state = STATE_STRING_MULTI;
            } else { // no, its an empty string
                prev_char(scanner_context, ch);
                token->type = TOKEN_STRING;
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_STRING_MULTI: // we have opened a multi line string
            if (ch == '"') {     // we closing it
                current_state = STATE_STRING_MULTI_END;
                string_append(scanner_context->buffer, ch);
            } else { // adding symbol to buffer
                string_append(scanner_context->buffer, ch);
            }
            break;

        case STATE_STRING_MULTI_END: //""" ... " - we are here, so we can continue closing a string
                                     // or get a mistake
            if (ch == '"') {
                current_state = STATE_STRING_MULTI_END_2;
            } else { // getting a mistake
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_STRING_MULTI_END_2: //""" ... "" - we are here, so we can continue closing a
                                       // string or get a mistake
            if (ch == '"') {
                token->buffer = scanner_context->buffer->data;
                token->type = TOKEN_STRING;
            } else {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_COMMENT_LINE:         // we don't care what inside comment, we just waiting for new line
            if (ch == '\n') {            // if its a new line
                token->type = TOKEN_EOL; // end of line token
                string_clear(scanner_context->buffer);      // clearing from comment
                string_append(scanner_context->buffer, ch); // adding new line
                token->buffer = scanner_context->buffer->data;
                return ERR_OK;
            }
            break;

        case STATE_COMMENT_BLOCK_STAR: // we have opened the block comment, we just waiting for
                                       // closing symbol
            if (ch == '*') {
                current_state = STATE_COMMENT_BLOCK; // here it is, we going to next state
            }
            break;

        case STATE_COMMENT_BLOCK: // and hope that is will be a second closing symbol
            if (ch == '/') {
                string_clear(scanner_context->buffer); // yes, its second closing symbol, we
                                                       // clearing our buffer from comment
                current_state = STATE_START;           // going to start state
            } else {
                current_state = STATE_COMMENT_BLOCK_STAR; // or going back to wait for the first
                                                          // closing symbol again
            }
            break;

        default: // addictional safety
            return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
        }
    }
}
