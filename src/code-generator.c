/**
 * @file code-generator.c
 * @brief Implementation of code generatore from AST nodes
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-15
 */
#include "code-generator.h"
#include "ast.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Declarations of functions before use */
static void print_binary_op(ASTNode* node);
static void print_literals(ASTNode* node);
static void print_string_literal(ASTNode* node);
static void print_fundef(ASTNode *node);
static void print_funcall(ASTNode *node);
static void print_unary(ASTNode * node);

ErrorCode code_generator(ASTNode* node){
    if(node == NULL){
	return ERR_OK;
    }

    switch (node->type) {
    case (AST_LITERAL):
        print_literals(node);
        break;
    case (AST_BINARY_OP):
        code_generator(node->data.binary_op.operand1);
        code_generator(node->data.binary_op.operand2);
        /* In our case, root of binary subtree contain TokenType of operator
         * As a consequence, we can't to handle root with code_generator function*/
        print_binary_op(node);
        break;
    case (AST_IDENTIFIER):
        printf("PUSHS LF@%s\n", node->data.identifier.name);
        break;
    case (AST_UNARY_OP):
        print_unary(node);
        break;
    case (AST_UNIT):
        printf("PUSHS nil@nil\n");
        break;
    case (AST_FUNDEF):
        print_fundef(node);
        break;
    case (AST_CALL):
        print_funcall(node);
        break;
    default:
        break;
    }
    return ERR_OK;
}

/**
 * @brief Print binary operators
 * @param ASTNode* node - AST nodes with binary operator tpye*/
static void print_binary_op(ASTNode* node) {
    switch (node->data.binary_op.op_type) {
    case (TOKEN_MUL):
        printf("MULS\n");
        break;
    case (TOKEN_PLUS):
        if (node->datatype == String_t) {
            /* All literals and variables we put on stack top (it's easy further to work with them)
             * Due to absence instruction for stack concatenation - we need temporary variables for intermediate result */
            printf("POPS GF@concat_op$2\n");
            printf("POPS GF@concat_op$1\n");
            printf("CONCAT GF@concat_tmp$1 GF@concat_op$1 GF@concat_op$2\n");
            printf("PUSHS GF@concat_tmp$1\n");
        } else {
            printf("ADDS\n");
        }
        break;
    case (TOKEN_MINUS):
        printf("SUBS\n");
        break;
    case (TOKEN_SLASH):
        /* 2 types of div: IDIV - i(nteger)div, else - div*/
        if (node->datatype == Int_t) {
            printf("IDIVS\n");
        } else {
            printf("DIVS\n");
        }
        break;
    case (TOKEN_LESS):
        printf("LTS\n");
        break;
    /* less or equal <= <=> not greater*/
    case (TOKEN_LESS_EQUAL):
        printf("GTS\n");
        printf("NOTS\n");
        break;
    case (TOKEN_GREATER):
        printf("GTS\n");
        break;
    /* greater or equal <= <=> not less*/
    case (TOKEN_GREATER_EQUAL):
        printf("LTS\n");
        printf("NOTS\n");
        break;
    case (TOKEN_EQ):
        printf("EQS\n");
        break;
    case (TOKEN_NEQ):
        printf("EQS\n");
        printf("NOTS\n");
        break;
    default:
        break;
    }
}

static void print_literals(ASTNode* node) {

    switch (node->data.literal.literal_type) {
    case (TOKEN_INT_NUMBER):
        printf("PUSHS int@%s\n", node->data.literal.value_buffer);
        break;
    case (TOKEN_STRING_LITERAL):
        printf("PUSHS string@");
        print_string_literal(node);
        break;
    case (TOKEN_DOUBLE_NUMBER):
        /* According to specification - float numbers must be print by %a
         * strtod makes conversion from char* to double, where it finish i don't care - NULL */
        printf("PUSHS float@%a\n", strtod(node->data.literal.value_buffer, NULL));
        break;
    default:
        break;
    }
}

static void print_string_literal(ASTNode* node) {
    size_t counter = 0;
    while(node->data.literal.value_buffer[counter] != '\0') {
        switch (node->data.literal.value_buffer[counter]){
            case ' ':
                printf("\\032");
                break;
            case '\n':
                printf("\\010");
                break;
            case '\t':
                printf("\\009");
                break;
            case '\r':
                printf("\\013");
                break;
            case '\\':
                printf("\\092");
                break;
            case '#':
                printf("\\035");
                break;
            default:
                printf("%c", node->data.literal.value_buffer[counter]);
                break;
        }
        counter++;
    }
    printf("\n");
}

void print_header(void) {
    /* .IFJcode26 must be in every compilied program */
    printf(".IFJcode26\n");
    /* For concatenation we need extra temporary for intermediate result
     * I created shared variables for every concatenation in program */
    printf("DEFVAR GF@concat_tmp$1\n");
    printf("DEFVAR GF@concat_op$1\n");
    printf("DEFVAR GF@concat_op$2\n");
}

static void print_fundef(ASTNode *node){
        printf("LABEL %s\n", node->data.fundef.name);
        /* enter instruction */
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");
        /* pop params from stack 
         * use something like analogue of stdcall */
        for(int param = 0; param < node->data.fundef.param_count; param++){
            printf("DEFVAR LF@%s\n", node->data.fundef.params[param]->data.identifier.name);
            printf("POPS LF@%s\n", node->data.fundef.params[param]->data.identifier.name);
        }
        code_generator(node->data.fundef.body);
        printf("POPFRAME\n");
        printf("RETURN\n");
}

static void print_funcall(ASTNode *node){
     for(int arg = node->data.call.arg_count - 1; arg >= 0; arg--){
        /* we put all arguments on stack, so that enough to push them all */
        code_generator(node->data.call.args[arg]);
    }
    printf("CALL %s\n", node->data.call.func_name);
}

static void print_unary(ASTNode * node){
    /* Logical NOTS return bool type - can't be used here
     * To change variables sign: substruct it from 0 
     * Firstly we put 0 on stack*/
    if (node->data.unary_op.operand->datatype == Int_t) {
        printf("PUSHS int@0\n");
    } else {
        printf("PUSHS float@0x0p+0\n");
    }
    /* Put operand*/
    code_generator(node->data.unary_op.operand);

    /* 0 - operand on stack top*/
    printf("SUBS\n");
}
