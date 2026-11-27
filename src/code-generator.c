/**
 * @file code-generator.c
 * @brief Implementation of code generatore from AST nodes
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @coauthor Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @date 2026-11-15
 */

/*AI use: AI help was used to generate doxygen comments to functions*/
#include "code-generator.h"
#include "ast.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct LocalVar {
    const char* name;
    int scope_id;
    struct LocalVar* next;
} LocalVar;

/* Declarations of functions before use */
static void print_binary_op(ASTNode* node);
static void print_literals(ASTNode* node);
static void print_string_literal(ASTNode* node);
static bool print_fundef(ASTNode* node);
static void print_funcall(ASTNode* node);
static void print_unary(ASTNode* node);
static void print_program(ASTNode* node);
static void print_block(ASTNode* node);
static void print_if(ASTNode* node);
static void print_while(ASTNode* node);
static void print_return(ASTNode* node);
static void print_var(ASTNode* node);
static void print_assign(ASTNode* node);
static void print_builtin_print(void);
static void print_builtins(void);
static void print_builtin_readLine(void);
static void print_builtin_readInt(void);
static void print_builtin_readDouble(void);
static void print_builtin_chr(void);
static void print_builtin_strLength(void);
static void print_builtin_toInt(void);
static void print_builtin_ord(void);
static void print_builtin_toStr(void);
static void print_builtin_subStr(void);
static bool declare_local_vars(ASTNode* node, LocalVar** head);

static bool is_var_in_list(LocalVar* head, const char* name, int scope_id) {
    while (head != NULL) {
        if (head->scope_id == scope_id && strcmp(head->name, name) == 0) {
            return true;
        }
        head = head->next;
    }
    return false;
}
static bool add_var(LocalVar** head, const char* name, int scope_id) {
    LocalVar* tmp = malloc(sizeof(LocalVar));
    if (tmp == NULL) {
        return false;
    }
    tmp->name = name;
    tmp->scope_id = scope_id;
    tmp->next = *head;
    *head = tmp;
    return true;
}
static void free_var_list(LocalVar* head) {
    while (head != NULL) {
        LocalVar* tmp = head;
        head = head->next;
        free(tmp);
    }
    return;
}
ErrorCode code_generator(ASTNode* node) {
    if (node == NULL) {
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
        printf("PUSHS LF@%s$%d\n", node->data.identifier.name, node->data.identifier.scope_id);
        break;
    case (AST_UNARY_OP):
        print_unary(node);
        break;
    case (AST_UNIT):
        printf("PUSHS nil@nil\n");
        break;
    case (AST_FUNDEF):
        if (!print_fundef(node)) {
            return error_report(ERR_INTERNAL, NO_POS, NO_POS);
        }
        break;
    case (AST_CALL):
        print_funcall(node);
        break;
    case (AST_PROGRAM):
        print_program(node);
        break;
    case (AST_BLOCK):
        print_block(node);
        break;
    case (AST_IF):
        print_if(node);
        break;
    case (AST_WHILE):
        print_while(node);
        break;
    case (AST_RETURN):
        print_return(node);
        break;
    case (AST_VAR):
        print_var(node);
        break;
    case (AST_ASSIGN):
        print_assign(node);
        break;
    case (AST_CONVERT):
        /* Push converted value on stack first,
         * then convert it (Int -> Double) on stack top */
        code_generator(node->data.convert.body);
        printf("INT2FLOATS\n");
        break;
    default:
        break;
    }
    return ERR_OK;
}

/**
 * @brief Print binary operators
 * @param node - AST nodes with binary operator tpye*/
static void print_binary_op(ASTNode* node) {
    switch (node->data.binary_op.op_type) {
    case (TOKEN_MUL):
        printf("MULS\n");
        break;
    case (TOKEN_PLUS):
        if (node->datatype == STRING_TYPE) {
            /* All literals and variables we put on stack top (it's easy further to work with them)
             * Due to absence instruction for stack concatenation - we need temporary variables for intermediate result
             */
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
        if (node->datatype == INT_TYPE) {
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
    int counter = 0;
    while (node->data.literal.value_buffer[counter] != '\0') {
        unsigned char c = (unsigned char)node->data.literal.value_buffer[counter];
        if (c <= 32 || c == 35 || c == 92) { // if it's an escape sequence- we have to write it in the form of \xyz
            printf("\\%03d", c);
        } else { // else just writing this symbol
            printf("%c", c);
        }
        counter++;
    }
    printf("\n");
}

void print_header(void) {
    /* .IFJcode26 must be in every compilied program */
    printf(".IFJcode26\n");
    /* For concatenation we need extra temporary for intermediate result
     * I created shared variables for every concatenation in program
     *
     * AI use:
     * I used to create local variables to provide concatenation, AI proposed to make them global
     * I should have done it with local variables,
     * but it would have required creating local variables each individual time
     */
    printf("DEFVAR GF@concat_tmp$1\n");
    printf("DEFVAR GF@concat_op$1\n");
    printf("DEFVAR GF@concat_op$2\n");
}

static bool print_fundef(ASTNode* node) {
    printf("LABEL %s\n", node->data.fundef.name);
    /* enter instruction */
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    LocalVar* declared_vars = NULL;
    /* pop params from stack from end to bottom
     * use something like analogue of Pascal convention
     * AI use:
        After code review got recommended from AI to change into Pascal convention, but after closer look to a
     specification It doesn't matter a lot, so we have decided to remain Pascal*/
    for (int param = node->data.fundef.param_count - 1; param >= 0; param--) { //
        ASTNode* p = node->data.fundef.params[param];
        int sid = p->data.identifier.scope_id;
        if (!add_var(&declared_vars, p->data.identifier.name, sid)) {
            return false;
        }
        printf("DEFVAR LF@%s$%d\n", p->data.identifier.name, sid);
        printf("POPS LF@%s$%d\n", p->data.identifier.name, sid);
    }
    if (!declare_local_vars(node->data.fundef.body, &declared_vars)) {
        free_var_list(declared_vars);
        return false;
    }
    code_generator(node->data.fundef.body);
    printf("POPFRAME\n");
    printf("RETURN\n");
    free_var_list(declared_vars);
    return true;
}

static void print_funcall(ASTNode* node) {
    for (int arg = 0; arg < node->data.call.arg_count; arg++) {
        /* we put all arguments on stack from left to right, so that enough to push them all */
        code_generator(node->data.call.args[arg]);
    }
    printf("CALL %s\n", node->data.call.func_name);
}

static int get_label_id(void) { // Generates a unique integer identifier for assembly labels to prevent name collisions
                                // in control flow structures (if, while)
                                // AI use:
                                // after code review AI recommended to add this func to prevent name collisions
    static int label_counter = 0;
    return label_counter++;
}

static void print_unary(ASTNode* node) {
    /* Logical NOTS return bool type - can't be used here
     * To change variables sign: substruct it from 0
     * Firstly we put 0 on stack*/
    if (node->data.unary_op.operand->datatype == INT_TYPE) {
        printf("PUSHS int@0\n");
    } else {
        printf("PUSHS float@0x0p+0\n");
    }
    /* Put operand*/
    code_generator(node->data.unary_op.operand);

    /* 0 - operand on stack top*/
    printf("SUBS\n");
}
/**
 * @brief Generates complete IFJcode26 program from AST root
 * @details Emits program header, initial jump to @main entry point,
 *          all defined functions, and the entry point initialization wrapper.
 * @param node Pointer to AST_PROGRAM node
 */
static void print_program(ASTNode* node) {
    print_header(); // Print mandatory prologue and shared global helper variables
    const char* main_func_name = "main";
    for (int i = 0; i < node->data.program.function_count; i++) { // we are looking for a main function
        ASTNode* func = node->data.program.functions[i];
        if (func != NULL && func->data.fundef.is_main) { // we have found the main
            main_func_name = func->data.fundef.name;     // copying the name of our main function
            break;                                       // leaving the for loop
        }
    }
    printf("JUMP $$main_start\n");                                // from the start jump to main function
    for (int i = 0; i < node->data.program.function_count; i++) { // genering every function
        code_generator(node->data.program.functions[i]);
    }
    print_builtins();
    /* Entry point wrapper: prepares base frame and calls @main function */
    printf("LABEL $$main_start\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("CALL %s\n", main_func_name);
    printf("POPFRAME\n");
    printf("CLEARS\n");
}
/**
 * @brief Generates IFJcode26 instructions for a statement block
 * @details Sequentially traverses and emits code for all statements within the block
 * @param node Pointer to AST_BLOCK node
 */
static void print_block(ASTNode* node) {
    for (int i = 0; i < node->data.block.stmt_count; i++) {
        code_generator(node->data.block.statements[i]); // generation all statements in the block
    }
}
/**
 * @brief Generates conditional branching instructions (if-then / if-then-else)
 * @details Evaluates condition to boolean stack top, then uses JUMPIFNEQS
 *          to conditionally jump to else-branch (or end) using unique label identifiers
 * @param node Pointer to AST_IF node
 */
static void print_if(ASTNode* node) {
    int id = get_label_id();                            // getting unique id
    code_generator(node->data.if_stmt.condition);       // generating condition
    printf("PUSHS bool@true\n");                        // checking the condition
    if (node->data.if_stmt.else_branch != NULL) {       // if we have else state
        printf("JUMPIFNEQS $$if_else$%d\n", id);        // if condition failes - going to else state
        code_generator(node->data.if_stmt.then_branch); // generating "then"(what to do if condition is true)
        printf("JUMP $$if_end$%d\n", id);               // and after then going straight to and, skipping the else state
        printf("LABEL $$if_else$%d\n", id);             // we are at the else state
        code_generator(node->data.if_stmt.else_branch); // generating else state
        printf("LABEL $$if_end$%d\n", id);              // we are at the end
    } else {                                            // if we don't have else state
        printf("JUMPIFNEQS $$if_end$%d\n", id);         // if condition failes- going straight to end
        code_generator(node->data.if_stmt.then_branch); //"then" part
        printf("LABEL $$if_end$%d\n", id);              // end of if
    }
}
/**
 * @brief Generates loop control flow instructions for while statement
 * @details Evaluates condition before each iteration, exits loop via JUMPIFNEQS
 *          on false, and jumps back to start label after body execution
 * @param node Pointer to AST_WHILE node
 */
static void print_while(ASTNode* node) {
    int id = get_label_id();                         // getting our unique id
    printf("LABEL $$while_start$%d\n", id);          // mark where while starts
    code_generator(node->data.while_stmt.condition); // generating while condition
    printf("PUSHS bool@true\n");                     // checking the condition
    printf("JUMPIFNEQS $$while_end$%d\n", id);       // if it failes- jump to end
    code_generator(node->data.while_stmt.body);      // while body generating
    printf("JUMP $$while_start$%d\n", id);           // at the end of while body- going to start, because it's a loop
    printf("LABEL $$while_end$%d\n", id);            // while ended
}
/**
 * @brief Generates function return instructions
 * @details Evaluates return expression (or pushes nil@nil if void),
 *          destroys current local frame (POPFRAME), and returns to caller
 * @param node Pointer to AST_RETURN node
 */
static void print_return(ASTNode* node) {
    if (node->data.return_stmt.expr == NULL) { // if it's a NULL - it's a Unit value
        printf("PUSHS nil@nil\n");             // printing Unit(nil@nil)
    } else {
        code_generator(node->data.return_stmt.expr); // if not NULL - we have something to return
    }
    printf("POPFRAME\n"); // deleting frame of what we returning frame
    printf("RETURN\n");   // return
}
/**
 * @brief Generates variable declaration and optional initialization
 * @details Emits DEFVAR in the local frame (LF@), evaluates the initializer expression
 *          if present, and pops the resulting value into the variable
 * @param node Pointer to AST_VAR node
 */
static void print_var(ASTNode* node) {
    if (node->data.var_decl.init_val != NULL) {
        code_generator(node->data.var_decl.init_val);
        printf("POPS LF@%s$%d\n", node->data.var_decl.name, node->data.var_decl.scope_id);
    }
}
/**
 * @brief Generates variable assignment instructions
 * @details Evaluates the right-hand side expression onto the data stack
 *          and stores the result into the local variable using POPS
 * @param node Pointer to AST_ASSIGN node
 */
static void print_assign(ASTNode* node) {
    code_generator(node->data.assign.body);
    printf("POPS LF@%s$%d\n", node->data.assign.name, node->data.assign.scope_id);
}
/**
 * @brief Generates IFJcode26 implementation for built-in print() function
 * @details Pops argument from stack, checks its type via TYPE instruction.
 *          If argument is Unit (nil@nil), prints "()", otherwise prints
 *          value via WRITE instruction. Returns Unit (nil@nil).
 */
static void print_builtin_print(void) {
    printf("LABEL print\n");         // label, so we can jump here
    printf("CREATEFRAME\n");         // creating local frame to initialize variables only in this frame
    printf("PUSHFRAME\n");           // pushing frame to stack
    printf("DEFVAR LF@val\n");       // defining value we want to print
    printf("POPS LF@val\n");         // initializating value from stack
    printf("DEFVAR LF@type\n");      // defining type variable
    printf("TYPE LF@type LF@val\n"); // checking what type our val has
    printf("JUMPIFNEQ $$print_value LF@type string@nil\n"); // if our print type Unit. If not - jumping to another state
    printf("WRITE string@()\n");                            // printing ()
    printf("JUMP $$print_end\n");                           // and jumping to end
    printf("LABEL $$print_value\n");                        // we are at another state
    printf("WRITE LF@val\n");                               // printing every other from Unit value
    printf("LABEL $$print_end\n");                          // we are at the end
    printf("PUSHS nil@nil\n");                              // print returning Unit value
    printf("POPFRAME\n");                                   // closing frame
    printf("RETURN\n");                                     // returning
}
/**
 * @brief Generates IFJcode26 implementation for built-in readLine() function
 * @details Reads line from standard input using READ. If EOF is reached (nil),
 *          replaces result with empty string (string@). Returns string to data stack.
 */
static void print_builtin_readLine(void) {
    printf("LABEL readLine\n"); // start same as at print_builtin_print()
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@res\n");      // same val, but res(result)
    printf("READ LF@res string\n"); // reading the line
    printf("DEFVAR LF@type\n");     // same as at print_builtin_print()
    printf("TYPE LF@type LF@res\n");
    printf("JUMPIFNEQ $$readLine_end LF@type string@nil\n"); // if our line is Unit, returning empty string, If not-
                                                             // just returning what we have read
    printf("MOVE LF@res string@\n");                         // if our line is Unit, returning empty string
    printf("LABEL $$readLine_end\n");
    printf("PUSHS LF@res\n"); // pushing our result
    printf("POPFRAME\n");     // same exiting
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in readInt() function
 * @details Reads integer from standard input using READ. If input is invalid
 *          or EOF is reached (nil), replaces result with int@0 per IFJ26 spec.
 */
static void print_builtin_readInt(void) {
    printf("LABEL readInt\n"); // start same as at print_builtin_print()
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@res\n");   // same val, but res(result)
    printf("READ LF@res int\n"); // reading the int value
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@res\n");                        // same as at print_builtin_print()
    printf("JUMPIFNEQ $$readInt_end LF@type string@nil\n"); // same as in write_builtin_readLine()
    printf("MOVE LF@res int@0\n"); // but if we have read Unit value(empty or EOF or error) - returning zero
    printf("LABEL $$readInt_end\n");
    printf("PUSHS LF@res\n"); // pushing our result
    printf("POPFRAME\n");     // same closing
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in readDouble() function
 * @details Reads float from standard input using READ. If input is invalid
 *          or EOF is reached (nil), replaces result with float@0x0p+0 (0.0).
 */
static void print_builtin_readDouble(void) {
    printf("LABEL readDouble\n"); // same as at print_builtin_print()
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@res\n");
    printf("READ LF@res float\n"); // reading the float value
    printf("DEFVAR LF@type\n");
    printf("TYPE LF@type LF@res\n"); // same as at the print_builtin_readLine()
    printf("JUMPIFNEQ $$readDouble_end LF@type string@nil\n");
    printf("MOVE LF@res float@0x0p+0\n"); // if we have Unit value- we have to return 0x0p+0(zero, but for floats)
    printf("LABEL $$readDouble_end\n");
    printf("PUSHS LF@res\n"); // same closing and pushing of the result
    printf("POPFRAME\n");
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in toInt() function
 * @details Converts floating-point number to integer by truncating decimal part
 *          using FLOAT2INT instruction.feat(code-generator): added toStr() and subStr() built-in functions
 */
static void print_builtin_toInt(void) {
    printf("LABEL toInt\n"); // same opening as at the print_builtit_print()
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@val\n");
    printf("POPS LF@val\n");             // initialization of val with double value we want to turn into Int
    printf("DEFVAR LF@res\n");           // defining variable where we would save our result
    printf("FLOAT2INT LF@res LF@val\n"); // turning into Int and saving to res variable
    printf("PUSHS LF@res\n");            // same closing and pushing the result
    printf("POPFRAME\n");
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in strLength() function
 * @details Calculates string length in characters using STRLEN instruction.
 */
static void print_builtin_strLength(void) {
    printf("LABEL strLength\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");          // same opening as at the print_builtint_print()
    printf("DEFVAR LF@s\n");        // same val, but s(string)
    printf("POPS LF@s\n");          // initialization of s with string, which we want to use
    printf("DEFVAR LF@res\n");      // defining variable where we would save our result
    printf("STRLEN LF@res LF@s\n"); // counting strlen and saving to our res variable
    printf("PUSHS LF@res\n");       // same closing and pushing the result
    printf("POPFRAME\n");
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in chr() function
 * @details Converts ASCII code (0-127) to a single-character string using INT2CHAR.
 *          Values outside range trigger runtime error 58 in interpreter.
 */
static void print_builtin_chr(void) {
    printf("LABEL chr\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");               // same opening as at the print_builtin_print()
    printf("DEFVAR LF@code\n");          // same val, but code value to return into char
    printf("POPS LF@code\n");            // initialization of code with int, which we want to turn into char
    printf("DEFVAR LF@res\n");           // defining variable where we would save our result
    printf("INT2CHAR LF@res LF@code\n"); // turning int to char and saving to our res variable
    printf("PUSHS LF@res\n");            // same closing and pushing the result
    printf("POPFRAME\n");
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in ord() function
 * @details Extracts ASCII code of character at specified index using STRI2INT.
 *          Performs boundary checks (index < 0 or index >= length); returns -1
 *          if index is out of bounds or string is empty.
 */
static void print_builtin_ord(void) {
    printf("LABEL ord\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n"); // same opening as at the print_builtin_print()
    printf("DEFVAR LF@index\n");
    printf("POPS LF@index\n"); // initialization of index with index, of char we want to turn into Int
    printf("DEFVAR LF@val\n");
    printf("POPS LF@val\n");                               // initialization of value with string, which we want to use
    printf("DEFVAR LF@isneg\n");                           // defining helping variable to chech if our index < 0
    printf("DEFVAR LF@res\n");                             // defining variable where we would save our result
    printf("LT LF@isneg LF@index int@0\n");                // isneg = if(index < 0)
    printf("JUMPIFEQ $$ord_invalid LF@isneg bool@true\n"); // if index < 0- going to ord_invalid label, if no- continue
    printf("DEFVAR LF@len\n");                             // defining helping variable to check if index > strlen
    printf("STRLEN LF@len LF@val\n");                      // len = strlen(val), val- our string value
    printf("DEFVAR LF@is_inbound\n");                      // helping variable to check if it index is in bound or not
    printf("LT LF@is_inbound LF@index LF@len\n");          // is_inbound = if(index < len)
    printf("JUMPIFEQ $$ord_invalid LF@is_inbound bool@false\n"); // if index > len- going to ord_invalid label, if no-
                                                                 // continue
    printf("STRI2INT LF@res LF@val LF@index\n");                 // res = str2int(val, index)
    printf("JUMP $$ord_end\n");                                  // and going to end, because here is everything OK
    printf("LABEL $$ord_invalid\n");                             // if something fails
    printf("MOVE LF@res int@-1\n");                              // res = -1
    printf("LABEL $$ord_end\n");
    printf("PUSHS LF@res\n"); // same closing and pushing the result
    printf("POPFRAME\n");
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in toStr() function
 * @details Converts any value to string using TYPE inspection:
 *          int via INT2STR, float via FLOAT2STR (%.2f format),
 *          Unit to "()", and copies string values as-is.
 */
static void print_builtin_toStr(void) {
    printf("LABEL toStr\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n"); // same opening as at the print_builtin_print()
    printf("DEFVAR LF@val\n");
    printf("POPS LF@val\n");                           // initialization of value, which we want to transform to string
    printf("DEFVAR LF@res\n");                         // defining variable where we would save our result
    printf("DEFVAR LF@type\n");                        // defining variable where we will put type
    printf("TYPE LF@type LF@val\n");                   // looking what type we have
    printf("JUMPIFEQ $$Int2Str LF@type string@int\n"); // if int
    printf("JUMPIFEQ $$Float2Str LF@type string@float\n"); // if float
    printf("JUMPIFEQ $$Unit2Str LF@type string@nil\n");    // if string
    printf("MOVE LF@res LF@val\n");                        // just copying the string to result
    printf("JUMP $$toStr_end\n");                          // going to the end
    printf("LABEL $$Int2Str\n");                           // we are at int to string part
    printf("INT2STR LF@res LF@val\n");                     // just int to string and saving to result
    printf("JUMP $$toStr_end\n");                          // going to the end
    printf("LABEL $$Float2Str\n");                         // we are at float to string part
    printf("FLOAT2STR LF@res LF@val\n");                   // just float to str and saving to result
    printf("JUMP $$toStr_end\n");                          // going to the end
    printf("LABEL $$Unit2Str\n");                          // we are at Unit to string part
    printf("MOVE LF@res string@()\n");                     // moving into our res "()""
    printf("LABEL $$toStr_end\n");
    printf("PUSHS LF@res\n"); // same closing and pushing the result
    printf("POPFRAME\n");
    printf("RETURN\n");
}
/**
 * @brief Generates IFJcode26 implementation for built-in subStr() function
 * @details Extracts substring from start up to end index using a GETCHAR/CONCAT loop.
 *          Terminates program with runtime error 40 (EXIT int@40) if indices are
 *          negative, start > end, start >= length, or end > length.
 */
static void print_builtin_subStr(void) {
    printf("LABEL subStr\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n"); // same opening as at the print_builtin_print()
    printf("DEFVAR LF@end\n");
    printf("POPS LF@end\n");
    printf("DEFVAR LF@start\n");
    printf("POPS LF@start\n");
    printf("DEFVAR LF@val\n");
    printf("POPS LF@val\n");
    printf("DEFVAR LF@cond\n");            // defining helping variable to chech if our start or end are wrong
    printf("DEFVAR LF@res\n");             // defining variable where we would save our result
    printf("MOVE LF@res string@\n");       // res = ""
    printf("DEFVAR LF@char\n");            // defining helping variable to copy from val to res
    printf("LT LF@cond LF@start int@0\n"); // cond = if(start < 0)
    printf("JUMPIFEQ $$subStr_invalid LF@cond bool@true\n"); // if start < 0- going to subStr_invalid label, if no-
                                                             // continue
    printf("LT LF@cond LF@end int@0\n");                     // cond = if(end < 0)
    printf(
        "JUMPIFEQ $$subStr_invalid LF@cond bool@true\n"); // if end < 0- going to subStr_invalid label, if no- continue
    printf("GT LF@cond LF@start LF@end\n");               // cond = if(start > end);
    printf("JUMPIFEQ $$subStr_invalid LF@cond bool@true\n");  // if start > end going to subStr_invalid label, if no-
                                                              // continue
    printf("DEFVAR LF@len\n");                                // defining helping variable to check if index > strlen
    printf("STRLEN LF@len LF@val\n");                         // len = strlen(val), val- our string value
    printf("LT LF@cond LF@start LF@len\n");                   // cond = if(start < len)
    printf("JUMPIFEQ $$subStr_invalid LF@cond bool@false\n"); // if !(start < len)- going to subStr_invalid label, if
                                                              // no- continue
    printf("GT LF@cond LF@end LF@len\n");                     // cond= if(end > len)
    printf("JUMPIFEQ $$subStr_invalid LF@cond bool@true\n");  // if end > len- going to subStr_invalid label, if no-
                                                              // continue
    printf("LABEL $$subStr_loop\n");
    printf("LT LF@cond LF@start LF@end\n");               // cond = start < end
    printf("JUMPIFEQ $$substr_end LF@cond bool@false\n"); // if start == end, time to stop
    printf("GETCHAR LF@char LF@val LF@start\n");          // getting our char
    printf("CONCAT LF@res LF@res LF@char\n");             // res = res + char
    printf("ADD LF@start LF@start int@1\n");              // start++
    printf("JUMP $$subStr_loop\n");                       // going to start of the loop
    printf("LABEL $$subStr_invalid\n");                   // we are at the subStr error part
    printf("EXIT int@40\n");                              // returning error code
    printf("LABEL $$substr_end\n");
    printf("PUSHS LF@res\n"); // same closing and pushing the result
    printf("POPFRAME\n");
    printf("RETURN\n");
}
/**
 * @brief Emits all built-in runtime functions into generated IFJcode26 program
 * @details Placed before $$main_start entry point so built-in subroutines
 *          are accessible via CALL from anywhere in the program.
 */
static void print_builtins(void) {
    print_builtin_print();
    print_builtin_readLine();
    print_builtin_readInt();
    print_builtin_readDouble();
    print_builtin_toInt();
    print_builtin_chr();
    print_builtin_strLength();
    print_builtin_ord();
    print_builtin_toStr();
    print_builtin_subStr();
}
static bool declare_local_vars(ASTNode* node, LocalVar** head) {
    if (node == NULL) {
        return true;
    }
    switch (node->type) {
    case AST_WHILE:
        declare_local_vars(node->data.while_stmt.body, head);
        break;
    case AST_IF:
        declare_local_vars(node->data.if_stmt.then_branch, head);
        declare_local_vars(node->data.if_stmt.else_branch, head);
        break;
    case AST_BLOCK:
        for (int i = 0; i < node->data.block.stmt_count; i++) {
            declare_local_vars(node->data.block.statements[i], head);
        }
        break;
    case AST_VAR:
        if (!is_var_in_list(*head, node->data.var_decl.name, node->data.var_decl.scope_id)) {
            printf("DEFVAR LF@%s$%d\n", node->data.var_decl.name, node->data.var_decl.scope_id);
            if (!add_var(head, node->data.var_decl.name, node->data.var_decl.scope_id)) {
                return false;
            }
        }
        break;
    default:
        break;
    }
    return true;
}
