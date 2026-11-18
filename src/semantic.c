/**
 * @file semantic.c
 * @brief Implementation semantic actions
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-18
 */
#include"ast.h"
#include"symtable.h"
#include"parser.h"
#include"error.h"

static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode *node);
static ErrorCode create_symdata_fun(ASTNode *node, SymbolData* symdata);
static ErrorCode main_fun_treatment(ASTNode *node);

ErrorCode semantic_action(ASTNode *node){

    /* Create and init symtable stucture */
    Symtable symtbl;
    Symtable_Init(&symtbl);
    CHECK(fun_symtable_filling(&symtbl, node));

    Symtable_Free(&symtbl);
    return ERR_OK;
}

static ErrorCode fun_symtable_filling(Symtable* symtbl, ASTNode *node){

    if(node->type == AST_PROGRAM){
        /* Fill symtable with functions from AST */
        for(int fun_num = 0; fun_num < node->data.program.function_count; fun_num++){
            ASTNode *current_fun = node->data.program.functions[fun_num];
            /* Looking for a function - if it's already declarated - redefenition error */
            if(Symtable_Search(symtbl, current_fun->data.fundef.name) != NULL){
                return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
            }
            SymbolData symdata;
            CHECK(create_symdata_fun(current_fun, &symdata));
            if(Symtable_Insert(symtbl, current_fun->data.fundef.name, symdata) == false){
                return ERR_INTERNAL;
            }
            if(current_fun->data.fundef.is_main == true){
                CHECK(main_fun_treatment(current_fun));
            }
        }
    }

    return ERR_OK;
}

/* Main return type and parametrs treatment */
static ErrorCode main_fun_treatment(ASTNode *node){
    /* Main function according to specification must hasn't any arguments*/
    if(node->data.fundef.param_count != 0){
        return error_report(ERR_CALL_ARGS, NO_POS, NO_POS);
    /* Main function according to specification must has an Unit return type*/
    } else if(node->datatype != Unit_t){
        return error_report(ERR_TYPE, NO_POS, NO_POS);
    }
    return ERR_OK;
}

static ErrorCode create_symdata_fun(ASTNode *node, SymbolData* symdata){
    if(node->type == AST_FUNDEF){
        /* Pass a param_count */
        symdata->info.func.param_count = node->data.fundef.param_count;
        /* Pass a return type */
        symdata->info.func.return_type = node->datatype;
        /* Pass a node type(in symtable only function or variable type) */
        symdata->type = Function_T;
        for(int param_num = 0; param_num < symdata->info.func.param_count; param_num++){
            /* Pass param types */
            symdata->info.func.param_list[param_num] = node->data.fundef.params[param_num]->datatype;
        }
    }
    return ERR_OK;
}
