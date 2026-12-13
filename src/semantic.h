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

/** Maximum number of parameters of a built-in function */
#define MAX_BUILTIN_PARAM_NUM 3

/**
 * @brief Main semantic analysis function
 * @details Initializes the symtable, inserts built-in functions into it,
 *          calls the first and the second pass and frees the symtable after use
 *  @param node - ASTNode structure
 *  @return ERR_OK              - if success
 *          ERR_UNDEFINED       - variable doesn't exist
 *          ERR_TYPE            - wrong type
 *          ERR_INTERNAL        - internal error
 *          ERR_REDEFINITION    - insert a function that is already present in the table
 *          ERR_READONLY_WRITE  - assignment to val
 */
ErrorCode semantic_action(ASTNode* node);

/**
 * @brief Description of a built-in function
 * @details Contains the function name, the number of parameters,
 *          parameter types and the return type
 */
typedef struct {
    const char* name;                            ///< function name
    int param_count;                             ///< number of parameters
    DataType params_type[MAX_BUILTIN_PARAM_NUM]; ///< parameter types
    DataType return_type;                        ///< return type
} BuiltinFuncion;

#endif
