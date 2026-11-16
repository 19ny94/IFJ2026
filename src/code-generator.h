/**
 * @file code-generator.h
 * @brief Header of code generatore
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-15
 */

#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include "ast.h"
#include "error.h"

/**
 * @brief Code generator reсursive function
 * @param ASTNode *node - AST node, which
 * */
ErrorCode code_generator(ASTNode* node);

/**
 * @brief print header of every compilied output program
 * @details Every program must contain ".IFJcode26"
 * */
void print_header(void);

#endif
