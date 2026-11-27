/**
 * @file scanner.c
 * @brief Implementation file of scanner
 * @details This module reads the input stream of characters and converts
 *         it into a sequence of lexemes (tokens). Its operation is based on
 *         a deterministic finite automaton (DFA) that recognizes keywords,
 *         identifiers, numeric and string literals, as well as operators.
 *
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @coauthor Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-26
 */
#include "scanner.h"
#include "adt-stack.h"
#include "error.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void scanner_to_token(Token* token, Scanner* scanner, TokenTypes TOKEN) {
    token->type = TOKEN;
    token->buffer = scanner->buffer.data;
    token->trailing_comma = scanner->ends_trailing_comma;
}

/* Functions for handle indentation, to make code much more readable*/

/**
 * @brief Return top value from indentation stack by Get_stack_top()
 * @param scanner - scanner structure
 * @return value of indentation stack top
 */
static int top_indent(Scanner* scanner) { return get_stack_top(scanner->indent_stack).type.indent; }

/**
 * @brief Create an element of stack and push it
 * @details Stack in current implementation has a specific cell as an element
 *          We create this cell and assign the properties to it
 * @param scanner - scanner structure
 * @param level - current indentation level
 */
static void push_indent(Scanner* scanner, int level) {
    SData element;
    element.symbol = S_INDENT;
    element.type.indent = level;
    push_stack(scanner->indent_stack, element);
}

/**
 * @brief Make pop in loop while input level greater, than stack top
 * @param scanner - scanner structure
 * @param level - current indentation level
 * @return ERR_OK - if success
 *         ERR_LEXICAL - if error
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
 * @brief Send TOKEN_DEDEN as a result of get_next_token()
 * @param token - token structure*
 * @param scanner - scanner structure
 */
static ErrorCode send_dedent(Token* token, Scanner* scanner) {

    if (scanner->dedents_num != 0) {
        scanner_to_token(token, scanner, TOKEN_DEDENT);
        scanner->dedents_num--;
    }
    return ERR_OK;
}

const Keyword keyword_def[] = {
    {"def", TOKEN_DEF},       {"do", TOKEN_DO},         {"Double", TOKEN_DOUBLE}, {"else", TOKEN_ELSE},
    {"if", TOKEN_IF},         {"import", TOKEN_IMPORT}, {"Int", TOKEN_INT},       {"return", TOKEN_RETURN},
    {"String", TOKEN_STRING}, {"then", TOKEN_THEN},     {"Unit", TOKEN_UNIT},     {"val", TOKEN_VAL},
    {"var", TOKEN_VAR},       {"while", TOKEN_WHILE},
};

/**
 * @brief Set token type to keyword type, if token text is a keyword
 * @details Token is first marked as TOKEN_ID. If its text matches
 *          one of keywords in keyword_def, type is changed to that keyword
 * @param token - token read in identifier stat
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
    if (ch == EOF) {
        return;
    }
    ungetc(ch, scanner->file); // rolling back
    if (ch == '\t') {
        scanner->column -= 4; // normally 4 spaces
    } else if (ch == '\n') {
        scanner->line--;
        scanner->column--;
    } else {
        scanner->column -= 1; // every other example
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
    if (buffer->length + 1 >= buffer->capacity) { // if our buffer becoming bigger than capacity of it
        char* copy; // to avoid memory leak, because if we are doing realloc without it- in case of
                    // failed realloc We lose our previous memory block and cannot clear it with free
        copy = realloc(buffer->data,
                       buffer->capacity * 2); // we're doubling its size, since that's the best way to increase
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
static bool string_free(DynamicBuffer* buffer) {
    if (buffer == NULL) {
        return false;
    }
    free(buffer->data);
    buffer->data = NULL;
    buffer->length = 0;
    return true;
}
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
ErrorCode get_next_token(Token* token, Scanner* scanner_context) {
    string_clear(&scanner_context->buffer); // clearing dynamic buffer before using

    States current_state = STATE_START; // from the start state
    /* EOF in type char can be confused */
    int ch;
    int whitespaces = 0;         // num of white spaces from line begin
    bool in_indent = true;       // we are at start indent of a line
    bool tab_start_line = false; // if line starts with tabulator
    /* We handle trailing comma in one cykle:
     * Firtly we get EOL, but as a white sign in parentheses, set end_trailing_coma as true
     * If we get white sign - we continue in cycle
     * And if at cycle end we get ) - success trailing comma handle
     * Of course we can get another argument, parametr - we start loop
     * from the start and ends_trailing_comma become false */
    scanner_context->ends_trailing_comma = false;
    /* Send dedentation token */
    if (scanner_context->dedents_num != 0) {
        send_dedent(token, scanner_context);
        return ERR_OK;
    }

    while (1) {
        ch = next_char(scanner_context); // reading next symbol in the file
        switch (current_state) {
        case STATE_START:                            // at the start state we are
            token->line = scanner_context->line;     // saving the line number
            token->column = scanner_context->column; // saving the column number before reading the lexem,

            /* If tab on a start - set true for corresponding variable*/
            if (ch == '\t' && scanner_context->start_of_line) {
                tab_start_line = true;
                break;
            }

            /* For indentation handle we need only spaces from line begin*/
            if (ch == ' ' && scanner_context->start_of_line == true && in_indent) {
                whitespaces++;
                break;
            }

            // because we have to show the mistake on the start of it
            else if (ch == ' ' || ch == '\t' || ch == '\r') { // we are processing them in "next_char" macros, so here
                                                              // we just skip them
                break;
            }

            if (ch == '\n') {
                /* Reset our counting and bool variables */
                whitespaces = 0;
                tab_start_line = false;
                in_indent = true; // new line- new start indent
                if (scanner_context->start_of_line) {
                    /* empty line - skip it, no EOL */
                    break;
                }

                /* We got EOL - so we gonna read from very start of line */
                scanner_context->start_of_line = true;

                /* Inside parentheses can be EOL everywhere
                 * Good choice: just don't send them
                 * Also in specification written that
                 * LF inside parentheses are white signs */
                if (scanner_context->inside_parentheses > 0) {
                    /* Flag that we can finish after EOL inside parentheses */
                    scanner_context->ends_trailing_comma = true;
                    break;
                }

                /* After control all specific cases we can send EOL token*/
                scanner_to_token(token, scanner_context, TOKEN_EOL);
                return ERR_OK;
            }

            if (ch == EOF) {
                /* Parser expect that every line ends with EOL
                 * That cases is specified in specification that
                 * program needn't end with LF
                 * But in many cases parser can response with syntax error
                 */
                if (!scanner_context->start_of_line) {
                    scanner_context->start_of_line = true;
                    scanner_to_token(token, scanner_context, TOKEN_EOL);
                    return ERR_OK;
                }

                /* Here program ends, so level is 0
                 * We needn't rollback to previous symbol, cause
                 * int any cases scanner will send only EOF*/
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
                if (ch == '/') {       // it can be comment, so we need to doublecheck
                    in_indent = false; // start indent ended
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
                    // rolling back our ch, because we are returning INDENT/DEDENT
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
                current_state = STATE_SLASH; // going to slash state because we have more options how to deal with it
                break;
            case '0':
                current_state = STATE_ZERO;
                break;
            case '(':
                /* Change parametr of depth relative to parentheses*/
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
                /* We clean buffer because now it contain " also,
                 * but we only need value insude quotes*/
                string_clear(&scanner_context->buffer);
                current_state = STATE_STRING_QUOTE_1;
                break;
            default:
                if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) { // allowed start symbols for id
                    current_state = STATE_ID;                               // going to id state
                } else if (ch >= '1' && ch <= '9') {                        // if any number
                    current_state = STATE_INT;                              // goint to int state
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
        case STATE_ID: // we are at ID state
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_' ||
                (ch >= '0' && ch <= '9')) { // if it is something from allowed symbols- we keeping it
                APPEND_CHAR(scanner_context, ch);
            } else { // if it something not about id- rolling back- checking if it is a keyword -
                     // defining a token and returning
                prev_char(scanner_context, ch);
                token->buffer = scanner_context->buffer.data;
                is_keyword(token); // here we checking if it is the keyword
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_ID: // problem here is that we can't keep id like this: "__", we have
                                 // to have number or letter, thats why this state exists
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                (ch >= '0' && ch <= '9')) {       // if its an allowed symbol
                APPEND_CHAR(scanner_context, ch); // adding to buffer
                current_state = STATE_ID;         // going to normal id state
            } else if (ch == '_') {               // still no number or letter
                APPEND_CHAR(scanner_context, ch);
            } else { // if it not belong to id state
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
                /* According to specification: Non-zero literal can't start with a zero */
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix(not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else if ((ch >= '0' && ch <= '9') || ch == '_') {
                return error_report(ERR_LEXICAL, scanner_context->line,
                                    scanner_context->column); // lexical error
            } else {
                prev_char(scanner_context, ch); // rolling back
                scanner_to_token(token, scanner_context, TOKEN_INT_NUMBER);
                return ERR_OK;
            }
            break;
        case STATE_INT:                           // we are at the state for int
            if (ch >= '0' && ch <= '9') {         // if its just normal number- continue
                APPEND_CHAR(scanner_context, ch); // and adding number to buffer
            } else if (ch == '_') {
                current_state = STATE_UNDERLINE_INT; // going to security check state
            } else if (ch == '.') {
                current_state = STATE_DOT_CHECK; // going to double values state
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == 'E' || ch == 'e') {
                current_state = STATE_EXPONENT_START; // exponencial double state
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix(not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else {                            // something that don't belong to ing
                prev_char(scanner_context, ch); // rolling back
                scanner_to_token(token, scanner_context, TOKEN_INT_NUMBER);
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_INT:         // here we check if we don't have int like 1__000_0
            if (ch >= '0' && ch <= '9') { // if it number- we just return to int state
                current_state = STATE_INT;
                APPEND_CHAR(scanner_context, ch);
            } else { // if not- error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_DOT:                   // we have two options here
            if (ch >= '0' && ch <= '9') { // its just a double value
                current_state = STATE_DOUBLE;
                APPEND_CHAR(scanner_context, ch);
            } else { // or just a dot token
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
        case STATE_DOUBLE:                // state for double states
            if (ch >= '0' && ch <= '9') { // if it normal number- saving and continue reading
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == 'd' || ch == 'D') { // we can see this symbol only on the end of a double
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            } else if (ch == 'E' || ch == 'e') { // going to exponencial state
                current_state = STATE_EXPONENT_START;
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == '_') {
                current_state = STATE_UNDERLINE_DOUBLE;
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix(not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else {
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            }
            break;

        case STATE_UNDERLINE_DOUBLE:      // security state for double, so we don't have 1.000_000___000
            if (ch >= '0' && ch <= '9') { // if its normal number - we are fine
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_DOUBLE;
            } else { // we are not fine and returning error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_EXPONENT_START:                   // we have few ways where we can go from exponent
            if (ch == '+' || ch == '-') {            // we have an exponent with sign
                current_state = STATE_EXPONENT_SIGN; // and going to special state
                APPEND_CHAR(scanner_context, ch);
            } else if (ch >= '0' && ch <= '9') { // exponent with digits
                current_state = STATE_EXPONENT_DIGIT;
                APPEND_CHAR(scanner_context, ch);
            } else { // or error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_EXPONENT_DIGIT:        // normal double, but with exponent
            if (ch >= '0' && ch <= '9') { // normal number
                APPEND_CHAR(scanner_context, ch);
            } else if (ch == '_') { // going on security state for underlines
                current_state = STATE_UNDERLINE_EXPONENT;
            } else if (ch == 'd' || ch == 'D') { // end of double
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            } else if (ch == 'f' || ch == 'F' || ch == 'L') { // wrong suffix(not allowed)
                current_state = STATE_BAD_SUFFIX;
            } else { // something not from double
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_DOUBLE_NUMBER);
                return ERR_OK;
            }
            break;

        case STATE_EXPONENT_SIGN: // if we are here- we have only one options- read the number. Or
                                  // return a mistake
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
            } else { // we are not fine and returning error
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_BAD_SUFFIX:
            return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
        case STATE_LESS:
            if (ch == '=') { // it can also be less or equal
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
            if (ch == '=') { // it can also be greater or equal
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
            if (ch == '=') { // it also can be a logical operator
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
            if (ch == '=') { // here we can have only assign.
                APPEND_CHAR(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_NEQ);
                return ERR_OK;
            } else { // or a mistake
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;

        case STATE_SLASH:
            if (ch == '*') { // if it a start of block comment
                current_state = STATE_COMMENT_BLOCK_STAR;
                APPEND_CHAR(scanner_context, ch);
                if (scanner_context->comment_depth == 0) {
                    /* New comment starts, no newline inside it yet */
                    scanner_context->comment_with_eol = false;
                }
                scanner_context->comment_depth++;
            } else if (ch == '/') { // if it a start of line comment
                current_state = STATE_COMMENT_LINE;
                APPEND_CHAR(scanner_context, ch);
            } else {                            // if its deviding
                prev_char(scanner_context, ch); // returning char after '/' back to stream

                if (scanner_context->start_of_line) { // if '/' was the first token on the line
                    bool token_emitted = false;
                    ErrorCode err =
                        check_and_handle_indent(token, scanner_context, whitespaces, tab_start_line, &token_emitted);
                    if (err != ERR_OK) {
                        return err;
                    }

                    if (token_emitted) {
                        // Внимание: если сгенерировался INDENT/DEDENT, нужно не потерять сам '/'!
                        // Для этого откатываем и сам '/':
                        prev_char(scanner_context, '/');
                        return ERR_OK;
                    }
                }

                scanner_to_token(token, scanner_context, TOKEN_SLASH);
                return ERR_OK;
            }
            break;

        case STATE_STRING_QUOTE_1:         // we are here '"' and it can be a one line string or block
                                           // string
            if (ch == '\n' || ch == EOF) { // error, its a one line string. If it is an EOF, its an error too.
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            if (ch == '"') { // we see secong double quote
                current_state = STATE_STRING_QUOTE_2;
            } else if (ch == '\\') {
                current_state = STATE_STRING_ESCAPE;
            } else { // adding it to buffer and going to string state
                current_state = STATE_STRING;
                APPEND_CHAR(scanner_context, ch);
            }
            break;

        case STATE_STRING:
            if (ch == '"') { // string ended
                scanner_to_token(token, scanner_context, TOKEN_STRING_LITERAL);
                return ERR_OK;
            } else if (ch == '\n' || ch == EOF) { // error, its a one line string. If it is an EOF, its an error too.
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else if (ch == '\\') { // if its an escape sequence
                current_state = STATE_STRING_ESCAPE;
            } else { // adding it to buffer if it okay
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
            default: // unkown escape sequence
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_STRING_QUOTE_2: // we are at '""' and it can be an empty string or we can open
                                   // multi line string
            if (ch == '"') {       // we opened multi line string
                current_state = STATE_STRING_MULTI;
            } else { // no, its an empty string
                prev_char(scanner_context, ch);
                scanner_to_token(token, scanner_context, TOKEN_STRING_LITERAL);
                return ERR_OK;
            }
            break;

        case STATE_STRING_MULTI: // we have opened a multi line string """
            if (ch == '"') {     // we are MAYBE closing it
                current_state = STATE_STRING_MULTI_END;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else {
                APPEND_CHAR(scanner_context, ch); // adding symbol to buffer
            }
            break;

        case STATE_STRING_MULTI_END: //""" ... " - we are here, so we can continue closing a string
                                     // or get back to start
            if (ch == '"') {
                current_state = STATE_STRING_MULTI_END_2;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else { // getting a mistake
                /* If we get " - save it*/
                APPEND_CHAR(scanner_context, '"');
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_STRING_MULTI;
            }
            break;

        case STATE_STRING_MULTI_END_2: //""" ... "" - we are here, so we can continue closing a
                                       // string or get back to start
            if (ch == '"') {
                scanner_to_token(token, scanner_context, TOKEN_STRING_LITERAL);
                return ERR_OK;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            } else {
                /* Save two " in case that next symbol is not "*/
                APPEND_CHAR(scanner_context, '"');
                APPEND_CHAR(scanner_context, '"');
                APPEND_CHAR(scanner_context, ch);
                current_state = STATE_STRING_MULTI;
            }
            break;

        case STATE_COMMENT_LINE: // we don't care what inside comment, we just waiting for new line
            if (ch == '\n' || ch == EOF) {
                string_clear(&scanner_context->buffer);

                /* If on this line was only comment- ignoring the line */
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

                /* if there was some code- returning EOL or EOF for scanner to send it */
                prev_char(scanner_context, ch);
                current_state = STATE_START;
            }
            break;

        case STATE_COMMENT_BLOCK_STAR: // we have opened the block comment, we just waiting for
                                       // closing symbol
            if (ch == '\n') {
                whitespaces = 0;
                in_indent = true; // reading from new line, so we again in start indent
                scanner_context->comment_with_eol = true;
            }
            if (ch == '*') {
                current_state = STATE_COMMENT_BLOCK; // here it is, we going to next state
            } else if (ch == '/') {
                current_state = STATE_BLOCK_INSIDE_BLOCK;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
            }
            break;
        case STATE_BLOCK_INSIDE_BLOCK:
            if (ch == '*') { // we have opened another block comment inside other block comment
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
        case STATE_COMMENT_BLOCK: // and hope that is will be a second closing symbol
            if (ch == '/') {
                string_clear(&scanner_context->buffer); // yes, its second closing symbol, we
                                                        // clearing our buffer from comment
                scanner_context->comment_depth--;
                /* We still inside comment block */
                if (scanner_context->comment_depth > 0) {
                    current_state = STATE_COMMENT_BLOCK_STAR;
                    /* scanner_context->comment_depth == 0 - we on the end of the comment block
                     * scanner_context->comment_with_eol == true - we get newline inside comment
                     * scanner_context->inside_parentheses == 0 - if we inside parentheses: EOL is white sign
                     * !scanner_context->start_of_line - we send EOL only in case, when comment break the line. For
                     * example:
                     *
                     * we dont send EOL in case:                            But here:
                     *  def foo() =                                     def foo() =
                     *  /-* comment                                         var x = 1 + /-* comment
                     *   EOL in comment *-/                                     EOL on comment*-/ 2
                     *    var x = 1
                     *
                     */
                } else if (scanner_context->comment_depth == 0 && scanner_context->comment_with_eol == true &&
                           scanner_context->inside_parentheses == 0 && !scanner_context->start_of_line) {
                    /* We send EOL - so that a start of line */
                    scanner_context->start_of_line = true;
                    scanner_to_token(token, scanner_context, TOKEN_EOL);
                    return ERR_OK;
                } else {
                    current_state = STATE_START; // going to start state
                }
            } else if (ch == '*') {
                break;
            } else if (ch == '\n') {
                /* Newline after '*': comment has more lines
                 * go back inside comment */
                whitespaces = 0;
                in_indent = true;
                scanner_context->comment_with_eol = true;
                current_state = STATE_COMMENT_BLOCK_STAR;
            } else if (ch == EOF) {
                return error_report(ERR_LEXICAL, scanner_context->line, scanner_context->column);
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
