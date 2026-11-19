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
static ErrorCode block_filling(Symtable* symtbl, ASTNode *node);
static ErrorCode create_symdata_param(ASTNode *node, SymbolData* symdata);
static ErrorCode fun_body_filling(Symtable* symtbl, ASTNode *node);
static ErrorCode create_symdata_var(ASTNode *node, SymbolData *symdata);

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

static ErrorCode create_symdata_param(ASTNode *node, SymbolData* symdata){
    if (node != NULL){
        /*Parameters are constants at the highest level of the scope*/
        symdata->type = Variable_T;
        symdata->info.var.is_constant = true;
        symdata->info.var.datatype = node->datatype;
    }
    return ERR_OK;
}

static ErrorCode block_filling(Symtable* symtbl, ASTNode *node){
    if(node != NULL && node->type == AST_BLOCK){
        Symtable_EnterBlock(symtbl);

        for(int stmt_num = 0; stmt_num < node->data.block.stmt_count; stmt_num++){
            ASTNode *current_stmt = node->data.block.statements[stmt_num];
            if(current_stmt == NULL){
                continue;
            }

            if(current_stmt->type == AST_BLOCK){
                ErrorCode err = block_filling(symtbl, current_stmt);
                if(err != ERR_OK){
                    Symtable_LeaveBlock(symtbl);
                    return err;
                }
            }

            if(current_stmt->type == AST_VAR){
                if(Symtable_Search_CurrentScope(symtbl, current_stmt->data.var_decl.name) != NULL){
                    Symtable_LeaveBlock(symtbl);
                    return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
                }

                SymbolData symdata;
                symdata.type = Variable_T;
                symdata.info.var.is_constant = current_stmt->data.var_decl.is_const;
                symdata.info.var.datatype = current_stmt->datatype;

                if(Symtable_Insert(symtbl, current_stmt->data.var_decl.name, symdata) == false){
                    Symtable_LeaveBlock(symtbl);
                    return ERR_INTERNAL;
                }
            }
        }

        Symtable_LeaveBlock(symtbl);
    }

    return ERR_OK;
}

/*What's inside the function*/
static ErrorCode fun_body_filling(Symtable* symtbl, ASTNode *node){

    if(node != NULL && node->type == AST_FUNDEF){
        Symtable_EnterBlock(symtbl);
        for(int param_num = 0; param_num < node->data.fundef.param_count; param_num++){
            ASTNode *current_param = node->data.fundef.params[param_num];
            if(current_param == NULL){
                Symtable_LeaveBlock(symtbl);
                return ERR_INTERNAL;
            }

            if(Symtable_Search_CurrentScope(symtbl, current_param->data.identifier.name) != NULL){
                Symtable_LeaveBlock(symtbl);
                return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
            }

            SymbolData symdata;
            CHECK(create_symdata_param(current_param, &symdata));

            if(Symtable_Insert(symtbl, current_param->data.identifier.name, symdata) == false){
                Symtable_LeaveBlock(symtbl);
                return ERR_INTERNAL;
            }
        }

        if(node->data.fundef.body != NULL){
            ErrorCode err = block_symtable_filling(symtbl, node->data.fundef.body);
            if(err != ERR_OK){
                Symtable_LeaveBlock(symtbl);
                return err;
            }
        }

        Symtable_LeaveBlock(symtbl);
    }
    return ERR_OK;
}

static ErrorCode var_decl_treatment(Symtable* symtbl, ASTNode *node){

    if(node != NULL && node->type == AST_VAR){
        if(Symtable_Search_CurrentScope(symtbl, node->data.var_decl.name) != NULL){
            return error_report(ERR_REDEFINITION, NO_POS, NO_POS);
        }

        if(node->data.var_decl.init_val == NULL){
            return error_report(ERR_TYPE, NO_POS, NO_POS);
        }

        data_t init_type = UNKNOWN_t;
        CHECK(expr_treatment(symtbl, node->data.var_decl.init_val, &init_type));

        if(init_type == UNKNOWN_t || init_type == Unit_t){
            return error_report(ERR_TYPE, NO_POS, NO_POS);
        }

        if(node->datatype != UNKNOWN_t && node->datatype != init_type){
            return error_report(ERR_TYPE, NO_POS, NO_POS);
        }

        node->datatype = init_type;

        SymbolData symdata;
        symdata.type = Variable_T;
        symdata.info.var.is_constant = node->data.var_decl.is_const;
        symdata.info.var.datatype = init_type;

        if(Symtable_Insert(symtbl, node->data.var_decl.name, symdata) == false){
            return ERR_INTERNAL;
        }
    }

    return ERR_OK;
}