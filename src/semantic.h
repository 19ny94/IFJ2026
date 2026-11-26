/**
 * @file semantic.h
 * @brief Header of semantic actions
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-18
 */
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "error.h"

#define MAX_BUILTIN_PARAM_NUM 3

/**
 * @brief Main semantic analyse function
 * @details Function call first and second passing, initialization
 *          symtable structure and free it after use. Also insert
 *          built-in function in symtable
 *  @param node - ASTNode structure
 *  @return ERR_OK              - if success
 *          ERR_UNDEFINED       - variable doesn't exist
 *          ERR_TYPE            - wrong type
 *          ERR_INTERNAL        - internal error
 *          ERR_REDEFINITION    - insert a function that is already present in the table
 *          ERR_READONLY_WRITE  - assigment to val
 */
ErrorCode semantic_action(ASTNode* node);

typedef struct {
    const char* name;                            // function name
    int param_count;                             // num of params
    DataType params_type[MAX_BUILTIN_PARAM_NUM]; // parametrs type
    DataType return_type;                        // return type
} BuiltinFuncion;

#endif
