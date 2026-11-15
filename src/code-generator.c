/**
 * @file code-generator.c
 * @brief Implementation of code generatore from AST nodes
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-15
 */
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include"ast.h"
#include"error.h"
#include"code-generator.h"

/* Declaration */
static void print_binary_op(ASTNode *node);
static void print_literals(ASTNode *node);
static void print_string_literal(ASTNode *node);

ERROR_CODE code_generator(ASTNode* node){
    switch(node->type){
	case(AST_LITERAL):
	    print_literals(node);
	break;
	case(AST_BINARY_OP):
		code_generator(node->data.binary_op.operand1);
		code_generator(node->data.binary_op.operand2);
		/* In our case, root of binary subtree contain TokenType of operator
		 * As a consequence, we can't to handle root with code_generator function*/
		print_binary_op(node);
	break;
	case(AST_IDENTIFIER):
	    printf("PUSHS LF@%s\n", node->data.identifier.name);
	    break;
	case(AST_UNARY_OP):
		code_generator(node->data.unary_op.operand);
		printf("NOTS\n");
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
		    if(node->datatype == String_t){
			printf("DEFVAR TF@concat_tmp");
			printf("CONCAT TF@concat_tmp %s %s", code_generator(node->data.binary_op.operand1), code_generator(node->data.binary_op.operand2));
		    } else{
			printf("ADDS\n");
		    }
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

static void print_literals(ASTNode *node){

    switch(node->data.literal.literal_type){
		case(TOKEN_INT_NUMBER):
		    printf("PUSHS int@%s\n", node->data.literal.value_buffer);
		    break;
		case(TOKEN_STRING_LITERAL):
		    print_string_literal(node);
		    break;
		case(TOKEN_DOUBLE_NUMBER):
		    printf("PUSHS float@%s\n", node->data.literal.value_buffer);
		    break;
		default:
		break;
	}
}

static void print_string_literal(ASTNode *node){
    for(unsigned int i = 0; i < strlen(node->data.literal.value_buffer); i++){
	if(node->data.literal.value_buffer[i] == ' '){
	    printf("\\032");
	} else if(node->data.literal.value_buffer[i] == '\n'){
	    printf("\\010");
	} else if(node->data.literal.value_buffer[i] == '\t'){
	    printf("\\009");
	} else if(node->data.literal.value_buffer[i] == '\r'){
	    printf("\\013");
	} else if(node->data.literal.value_buffer[i] == '\\'){
	    printf("\\092");
	} else if(node->data.literal.value_buffer[i] == '#'){
	    printf("\\035");
	} else {
	    printf("%c", node->data.literal.value_buffer[i]);
	}
    }
    printf("\n");
}
