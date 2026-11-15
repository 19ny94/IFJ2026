/**
 * @file code-generator.h
 * @brief Header of code generatore
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-15
 */

#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include"error.h"
#include"ast.h"


/**
 * @brief Code generator reсursive function
 * @param ASTNode *node - AST node, which
 * */
ERROR_CODE code_generator(ASTNode* node);

#endif
