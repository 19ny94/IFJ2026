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

/**
 * @brief semantic actions
 *
 * */
ErrorCode semantic_action(ASTNode* node);

typedef struct {
    const char* name;        // function name
    int param_count;         // num of params
    DataType params_type[3]; // parametrs type
    DataType return_type;    // return type
} BuiltinFuncion;

#endif
