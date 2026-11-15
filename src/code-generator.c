/**
 * @file code-generator.c
 * @brief Implementation of code generatore from AST nodes
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-15
 */
#include<stdio.h>
#include<stdlib.h>
#include"ast.h"
#include"error.h"
#include"code-generator.h"

/* Declaration */
static void print_binary_op(ASTNode *node);

ERROR_CODE code_generator(ASTNode* node){
    switch(node->type){
	case(AST_LITERAL):
	    switch(node->data.literal.literal_type){
		case(TOKEN_INT_NUMBER):
		    printf("PUSHS int@%s\n", node->data.literal.value_buffer);
		    break;
		case(TOKEN_STRING_LITERAL):
		    printf("PUSHS string@%s\n", node->data.literal.value_buffer);
		    break;
		case(TOKEN_DOUBLE_NUMBER):
		    printf("PUSHS float@%s\n", node->data.literal.value_buffer);
		    break;
		default:
		break;
	    }
	break;
	case(AST_BINARY_OP):
		code_generator(node->data.binary_op.operand1);
		code_generator(node->data.binary_op.operand2);
		/* In our case, root of binary subtree contain TokenType of operator
		 * As a consequence, we can't to handle root with code_generator function*/
		print_binary_op(node);
	break;
	case(AST_IDENTIFIER):
	    printf("PUSHS LF@%s", node->data.identifier.name);
	    break;
	case(AST_UNARY_OP):
		code_generator(node->data.unary_op.operand);
		printf("NOTS");
	default:
	break;
    }
    return ERR_OK;
}


/**
 * @brief Print binary operators
 * @param ASTNode* node - AST nodes with binary operator tpye*/
static void print_binary_op(ASTNode *node){
	switch(node->data.binary_op.op_type){
		case(TOKEN_MUL):
		    printf("MULS\n");
		    break;
		case(TOKEN_PLUS):
		    printf("ADDS\n");
		    break;
		case(TOKEN_MINUS):
		    printf("SUBS\n");
		    break;
		case(TOKEN_SLASH):
		    /* 2 types of div: IDIV - i(nteger)div, else - div*/
		    if(node->datatype == Int_t){
			printf("IDIVS\n");
		    } else {
			printf("DIVS\n");
		    }
		    break;
		case(TOKEN_LESS):
		    printf("LTS\n");
		    break;
		/* less or equal <= <=> not greater*/
		case(TOKEN_LESS_EQUAL):
		    printf("GTS\n");
		    printf("NOTS\n");
		    break;
		case(TOKEN_GREATER):
		    printf("GTS\n");
		    break;
		/* greater or equal <= <=> not less*/
		case(TOKEN_GREATER_EQUAL):
		    printf("LTS\n");
		    printf("NOTS\n");
		    break;
		case(TOKEN_EQ):
		    printf("EQS\n");
		    break;
		case(TOKEN_NEQ):
		    printf("EQS\n");
		    printf("NOTS\n");
		    break;
	    default:
	    break;
	}
}
