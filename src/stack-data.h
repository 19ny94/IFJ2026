/**
 * @file stack-data.h
 * @brief Cell stack data definition
 * @details Stack can store three different
 * types of symbols (terminal, nonterminal, and marker)
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-14
 */

#ifndef STACK_DATA_H
#define STACK_DATA_H

#include "scanner.h" /* scanner header provides token types*/

/* About avlnode: including the avltree header here causes a cycle dependency.
 * As a result, include guards close, and we lose the structure definition.
 * Therefore, we only forward-declare the structure here;
 * the compiler will learn its contents later.
 */

/* Forward declaration, full definition is in symtable.h.
   Pointer to incomplete type is enough here and avoids include cycle. */
struct avlnode;

struct astnode;

/** Precedence relations stored as markers in the parser stack. */
typedef enum { M_SHIFT, M_REDUCE, M_EQ, M_X } PrecedenceMarker;

/* On the stack top there can be 3 different things
    - terminal    - a, represent token
    - nonterminal - E, reduction result
    - marker      - <,>,= part of precedence gramatic
    - scope       - scope for symtable
    - indent      - int number of whitespaces for indent handle
   */
typedef enum { S_TERMINAL, S_NONTERMINAL, S_MARKER, S_SCOPE, S_INDENT, S_ASTNODE } SymType;

/* One stack cell can hold three different kinds of symbols */
typedef struct {
    /* In this case, symbol can be token(TOKEN_ID..) or marker(<, >...)*/
    SymType symbol;

    /* Token type for terminals or precedence relation for markers as well the root of the scope.
     * Idea to implement this with using union was suggested by AI */
    union {
        TokenTypes token;
        PrecedenceMarker marker;
        /* We have only declared that this structure exists.
         * We will define its contents later */
        struct avlnode* scope_root;
        /* num of whitespaces*/
        int indent;
        /* AST tree structure */
        struct astnode* ast_tree;
    } type;
} SData;

#endif
