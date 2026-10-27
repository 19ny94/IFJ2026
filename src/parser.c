#include "parser.h"
#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Token current_token;

static void advance() {
    // current_token = get_next_token(); // а это функция сканера, чтобы получать токены, её пока нет :(
}

// мне пока лень писать комментарии, оно просто проверяет если токен - кейворд и значение правильное
static void expect_keyword(const char* keyword) {
    if (current_token.type == TOKEN_KEY_WORD && strcmp(current_token.buffer, keyword) == 0) {
        advance();
    } else {
        fprintf(stderr, "Syntax Error (error 2): Expected keyword '%s'\n", keyword);
        exit(2);
    }
}

// то же самое но с id
static void expect_id(const char* id) {
    if (current_token.type == TOKEN_ID && strcmp(current_token.buffer, id) == 0) {
        advance();
    } else {
        fprintf(stderr, "Syntax Error (error 2): Expected identifier '%s'\n", id);
        exit(2);
    }
}

// сейм щит, но с type
static void expect_token(TokenTypes type) {
    if (current_token.type == type) {
        advance();
    } else {
        fprintf(stderr, "Syntax Error (error 2): Unexpected token type\n");
        exit(2);
    }
}

// Prologue check
void parse_prologue() {
    expect_keyword("import");
    expect_id("ifj26");
    expect_token(TOKEN_DOT);
    expect_token(TOKEN_MUL);
}

int parse_program() {
    advance();

    parse_prologue();

    // parse_top_level_list(); // вот ну пока не имплементовано, да ок?

    return 0;
}
