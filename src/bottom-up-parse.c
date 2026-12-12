/**
 * @file bottom-up-parse.c
 * @brief Functions to provide bottom-up parsing, conversion token to terminal
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-15
 */

/* AI use:
 * After look_ahead() added in parser.c Danil provided two tokens: current and next
 * PSA used function get_next_token(), but after this change PSA started work badly
 * Final solution: use parser's advance() function
 * Used prompt:  «Why does the parser fail after the lookahead commit, and can PSA just use advance()?»*/
#include "bottom-up-parse.h"
#include "adt-stack.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "stack-data.h"
#include <stdbool.h>

/** Number of terminals */
#define NUM_OF_TERM 9
/** Number of precedence grammar rules */
#define NUM_OF_RULE 8

/**
 * @brief Enum for rules to track which one is being used
 */
typedef enum {
    RULE_ID,
    RULE_UNIT,
    RULE_UNARY,
    RULE_PARENTHESES,
    RULE_ADD,
    RULE_MUL,
    RULE_COMPARE,
    RULE_EQUAL
} RuleIndex;

/* Declaration before use */
static void marker_shift(ADTStack* precedence_stack, ADTStack* ast_node_stack, Token token);
static void marker_equal(ADTStack* precedence_stack, Token token);
static bool marker_reduce(ADTStack* precedence_stack, ADTStack* ast_node_stack);
static void ast_operation(ADTStack* precedence_stack, ADTStack* ast_node_stack, RuleIndex rule_index, int handle_start);

/***********************************************
 *                   AST                       *
 ***********************************************/

/* I've created some function to make it easier to build the AST
 * Because during PSA we only use binary or unary operations,
 * and we want to create trees with corresponding degrees of the tree's angles
 */

/**
 * @brief Create binary AST node for operators
 *
 * @param operator -> Type of operation( binary(+), binary(-), *, / etc.)
 * @param operand_1 -> node contain first operand
 * @param operand_2 -> node contain second operand
 * @return NULL - node creation error
 *         node - otherwise
 */
static ASTNode* ast_make_binary_tree(TokenTypes operator, ASTNode* operand_1, ASTNode* operand_2) {
    ASTNode* children[2] = {operand_1, operand_2};
    ASTNode* node = ast_make_tree(AST_BINARY_OP, NO_POS, NO_POS, 2, children);
    if (node == NULL) {
        return NULL;
    }
    node->data.binary_op.op_type = operator;
    return node;
}

/**
 * @brief Create unary AST node
 *
 * @param operation - unary operation type
 * @param operand - node contain operand
 * @return NULL - node creation error
 *         node - otherwise
 */
static ASTNode* ast_make_unary_tree(TokenTypes operation, ASTNode* operand) {
    ASTNode* node = ast_make_tree(AST_UNARY_OP, NO_POS, NO_POS, 1, &operand);
    if (node == NULL) {
        return NULL;
    }
    node->data.unary_op.op_type = operation;
    return node;
}

ASTNode* ast_psa_leaf(Token* token) {
    /* Token_to_precedence_terminal return TERM_ID for identifier and literals at the same time
     * So we can choose between two options */
    if (token->type == TOKEN_ID) {
        return ast_make_leaf(AST_IDENTIFIER, token->line, token->column, token->type, token->buffer);
    } else {
        return ast_make_leaf(AST_LITERAL, token->line, token->column, token->type, token->buffer);
    }
}

/***********************************************
 *                  RULES                      *
 ***********************************************/

/**
 * @brief Symbols used in the right-hand sides of precedence grammar rules.
 */
typedef enum {
    PSA_EXP,         // E
    PSA_ADD,         // +
    PSA_UNARY_MINUS, // Unary_minus
    PSA_MUL,         // *
    PSA_ID,          // i
    PSA_LP,          // (
    PSA_PP,          // )
    PSA_REL,         // <, <=, >=,>,
    PSA_EQ,          // ==, !=
} PrecedenceGrammar;

/**
 * @brief Right-hand side of one precedence grammar rule.
 */
typedef struct {
    PrecedenceGrammar gram_arr[3];
    int len;
} PrecedenceRule;

// clang-format off
/**
 * @brief Right-hand sides of grammar rules that reduce to E.
 * Each entry represents a production of the form E -> RHS.
 */
static const PrecedenceRule precedence_rule_table[] = {
    {{PSA_ID},                    1},     // E := i
    /* This rule I need for empty function body.
     * In IFJ26 body function can't be empty, must contain () at least
     * But at the same time, function can contain expression in every position
     * So () is subset of expression, and there needn't to make another rule in LL-grammar
     * Easily I can express it by PSA*/
    {{PSA_LP,            PSA_PP}, 2},     // E := ()
    {{PSA_UNARY_MINUS,  PSA_EXP}, 2},     // E := -E
    {{PSA_LP,  PSA_EXP,  PSA_PP}, 3},     // E := (E)
    {{PSA_EXP, PSA_ADD, PSA_EXP}, 3},     // E := E + E
    {{PSA_EXP, PSA_MUL, PSA_EXP}, 3},     // E := E * E
    {{PSA_EXP, PSA_REL, PSA_EXP}, 3},      // E := E compare E
    {{PSA_EXP, PSA_EQ, PSA_EXP},  3},      // E := E equals E
};

// clang-format on

/**
 * @brief Checks whether a stack item matches a symbol in a precedence rule.
 *
 * @details A precedence rule describes the expected handle using abstract
 * grammar symbols such as an expression (`PSA_EXP`), an operand (`PSA_ID`),
 * or an operator category (`PSA_ADD`, `PSA_MUL`, `PSA_LOGCOMP`).
 * This function compares one stack item with one such grammar symbol.
 *
 * `PSA_EXP` matches a stack item marked as `S_NONTERMINAL`. The other grammar
 * symbols match terminal stack items (`S_TERMINAL`) whose token type belongs
 * to the corresponding category. For example, `PSA_ADD` matches either
 * `TOKEN_PLUS` or `TOKEN_MINUS`.
 *
 * Markers and other non-terminal items do not match terminal grammar symbols.
 *
 * Illustration:
 *
 * Stack:       E       +       E
 *
 * Grammar:  PSA_EXP PSA_ADD PSA_EXP
 *              |        |       |
 *              V        V       V
 * this_fun:  true      true    true
 *
 * @param item Stack item to check.
 * @param expected grammar symbol expected at this position in the rule.
 * @return `true` if the stack item matches the expected grammar symbol;
 *         `false` otherwise.
 */
static bool matches_rule_symbol(SData item, PrecedenceGrammar expected) {

    /* As I assume, E is a non-terminal that always defines left part of rule*/
    if (expected == PSA_EXP) {
        return item.symbol == S_NONTERMINAL;
    }

    /* We don't have rule like E := E - it gives no sense, so gets only terminals(alias token)*/
    if (item.symbol != S_TERMINAL) {
        return false;
    }

    switch (expected) {

    /* In this and other cases, principle of work:
     * If we expect ID, and token on stack has type ID, INT or DOUBLE - we satisfied*/
    case PSA_ID:
        return item.type.token == TOKEN_ID || item.type.token == TOKEN_INT_NUMBER ||
               item.type.token == TOKEN_DOUBLE_NUMBER || item.type.token == TOKEN_STRING_LITERAL;

    case PSA_ADD:
        return item.type.token == TOKEN_PLUS || item.type.token == TOKEN_MINUS;

    case PSA_MUL:
        return item.type.token == TOKEN_MUL || item.type.token == TOKEN_SLASH;

    case PSA_UNARY_MINUS:
        return item.type.token == TOKEN_UNARY_MINUS;

    case PSA_LP:
        return item.type.token == TOKEN_LPAREN;

    case PSA_PP:
        return item.type.token == TOKEN_RPAREN;

    case PSA_REL:
        return item.type.token == TOKEN_LESS || item.type.token == TOKEN_LESS_EQUAL ||
               item.type.token == TOKEN_GREATER || item.type.token == TOKEN_GREATER_EQUAL;

    case PSA_EQ:
        return item.type.token == TOKEN_EQ || item.type.token == TOKEN_NEQ;

    /* Other cases is unexpected*/
    default:
        return false;
    }

    return false;
}

/***********************************************
 *          PRECEDENCE TABLE
 ***********************************************/

/**
 * @brief Checks whether the top of the parser stack allows a unary minus.
 * @details the function indicates, that next operator must be unary minus
 * In general, there are two main rules:
 *    1) As in regular math, we can use unary operator on a start of line, or bracketed expressions:
 *          for example: -1 + 2; 2 + (-1 + 3)
 *    2) In Scala expressions as "a + -b" is correct
 *
 * @param s Stack representing the already processed part of the expression.
 * @return true if a unary minus can appear next; false if a left operand is
 *         already present.
 */
static bool stack_expects_unary(ADTStack* s) {
    /* If stack is empty - that start of expression and we expected unary minus*/
    if (is_empty_stack(s)) {
        return true;
    }

    /* Let's see what stack hide*/
    SData top = get_stack_top(s);

    /* If top is non-terminal - we expect binary operator */
    if (top.symbol == S_NONTERMINAL) {
        return false;
    }

    /* After marker also expect unary - we
     * reduce generally in case of second argument of binary operators
     * I assume that expression as a "a + -b" */
    if (top.symbol == S_MARKER) {
        return true;
    }

    /* The same as with non-terminals - we expect binary operators after identifiers*/
    switch (top.type.token) {
    case TOKEN_ID:
    case TOKEN_INT_NUMBER:
    case TOKEN_DOUBLE_NUMBER:
    case TOKEN_STRING_LITERAL:
    case TOKEN_RPAREN:
        return false;

    /* From LeO's feedback: expressions as a "a + - - b" not correct
     * First unary minus must be identified correctly, so if already have one unary you don't expect
     * another one
     */
    case TOKEN_UNARY_MINUS:
        return false;

    /* For all other cases I assume that unary can be */
    default:
        return true;
    }
}

/* Just for get shift or reduce there no need
   to implement table for 16 operations*/
Terminal token_to_precedence_terminal(TokenTypes token) {
    switch (token) {

    case TOKEN_UNARY_MINUS:
        return TERM_UNARY;

    case TOKEN_ID:
    case TOKEN_INT_NUMBER:
    case TOKEN_DOUBLE_NUMBER:
    case TOKEN_STRING_LITERAL:
        return TERM_ID;

    case TOKEN_MUL:
    case TOKEN_SLASH:
        return TERM_MULDIV;

    case TOKEN_PLUS:
    case TOKEN_MINUS:
        return TERM_ADDSUB;

    case TOKEN_LESS:
    case TOKEN_LESS_EQUAL:
    case TOKEN_GREATER:
    case TOKEN_GREATER_EQUAL:
        return TERM_REL;

    case TOKEN_EQ:
    case TOKEN_NEQ:
        return TERM_EQ;

    case TOKEN_LPAREN:
        return TERM_LPAREN;

    case TOKEN_RPAREN:
        return TERM_RPAREN;

    /* Other tokens we don't need in precedence SA
     * That useful also for expression ending.
     * For example, we must finish when handle expression and get keyword "then",
     * All keywords, which we don't need is $-terminal for us*/
    default:
        return TERM_DL;
    }
}

// clang-format off

/**
 * @note Design evolution of the precedence table:
 * Initially, the table was designed as a 16x16 matrix to handle every operation individually.
 * Over time, it became clear that operations sharing the same precedence and associativity
 * could be grouped into compact categories.
 *
 * This approach significantly simplifies the table, making it more readable and maintainable.
 * Since the AST is constructed using the original input tokens, representing every token variant
 * as a distinct precedence terminal is unnecessary. Furthermore, grouping makes it straightforward
 * to preserve syntactic properties such as left-associativity.
 *
 * Precedence table:
 *              Unary_minus {*, /} {+, -} {<,<=...} {==, !=} i   (   )   $
 *  Unary_minus     <         >       >      >         >     <   <   >   >
 *  {*, /}          <         >       >      >         >     <   <   >   >
 *  {+, -}          <         <       >      >         >     <   <   >   >
 *  {<, <=..}       <         <       <      X         >     <   <   >   >
 *  {==, !=}        >         <       <      <         X     <   <   >   >
 *  i               >         >       >      >         >     X   X   >   >
 *  (               <         <       <      <         <     <   <   =   X
 *  )               X         >       >      >         >     X   X   >   >
 *  $               <         <       <      <         <     <   <   X   X
 *
 * The precedence table is declared as `static const` because
 * it is intended for internal use exclusively within this translation unit.
 * Since bottom-up expression parsing is encapsulated here, there is no need
 * to expose the table globally.
 */
static const PrecedenceMarker precedence_table[NUM_OF_TERM][NUM_OF_TERM] = {
    /*            Unary    {*, /}    {+, -}   {<, <=...} {==, !=}  i        (        )         $        */
    /*   Unary */{M_SHIFT, M_REDUCE, M_REDUCE, M_REDUCE, M_REDUCE, M_SHIFT, M_SHIFT, M_REDUCE, M_REDUCE},
    /*  {*, /} */{M_SHIFT, M_REDUCE, M_REDUCE, M_REDUCE, M_REDUCE, M_SHIFT, M_SHIFT, M_REDUCE, M_REDUCE},
    /*  {+, -} */{M_SHIFT, M_SHIFT,  M_REDUCE, M_REDUCE, M_REDUCE, M_SHIFT, M_SHIFT, M_REDUCE, M_REDUCE},
    /*{<,<=...}*/{M_SHIFT, M_SHIFT,  M_SHIFT,  M_X,      M_REDUCE, M_SHIFT, M_SHIFT, M_REDUCE, M_REDUCE},
    /* {==, !=}*/{M_SHIFT, M_SHIFT,  M_SHIFT,  M_SHIFT,  M_X     , M_SHIFT, M_SHIFT, M_REDUCE, M_REDUCE},
    /*    i    */{M_REDUCE,M_REDUCE, M_REDUCE, M_REDUCE, M_REDUCE, M_X,     M_X,     M_REDUCE, M_REDUCE},
    /*    (    */{M_SHIFT, M_SHIFT,  M_SHIFT,  M_SHIFT,  M_SHIFT,  M_SHIFT, M_SHIFT, M_EQ,     M_X     },
    /*    )    */{M_X,     M_REDUCE, M_REDUCE, M_REDUCE, M_REDUCE, M_X,     M_X,     M_REDUCE, M_REDUCE},
    /*    $    */{M_SHIFT, M_SHIFT,  M_SHIFT,  M_SHIFT,  M_SHIFT,  M_SHIFT, M_SHIFT, M_X,      M_X     }
};

// clang-format on

/***********************************************
 *              PRECEDENCE SA                   *
 ************************************************/

ErrorCode expression_parse(Token* token, ASTNode** result_subtree) {

    /* Create stack, doesn't use in SA except expressions*/
    ADTStack precedence_stack;
    /* Stack for AST nodes*/
    ADTStack ast_nodes_stack;
    init_stack(&precedence_stack);
    init_stack(&ast_nodes_stack);
    /* Put $ on stack bottom*/
    stack_enter(&precedence_stack);

    /* Infinite cycle - we don't know when we finish*/
    while (true) {

        /* If we expect an unary operator - clarify that - is unary */
        if (token->type == TOKEN_MINUS && stack_expects_unary(&precedence_stack)) {
            token->type = TOKEN_UNARY_MINUS;
        }

        /* Take first token from stack and turn it to terminal */
        Terminal stack_top = token_to_precedence_terminal(first_stack_token(&precedence_stack).type.token);
        /* Take input token and turn it to terminal */
        Terminal input = token_to_precedence_terminal(token->type);

        /* Loop termination condition */
        if (stack_top == TERM_DL && input == TERM_DL) {
            /* but this condition can also hold true for a missing expression, for example:
             *
             *  if  then
             *     ^
             *     |
             *  That must be expression here, but it doesn't
             *  So we have $ on stack, and get $ as a input terminal, because "then" represent
             * $_terminal. So we can surely say that we met the condition only in case, when we have
             * E on stack. That means, that we applied N number of rules
             */

            /* Control that: STACK[E]*/
            if (precedence_stack.top == 2 && get_stack_top(&precedence_stack).symbol == S_NONTERMINAL) {
                /* There are no errors, ERR_OK is 0 in enum */
                *result_subtree = get_stack_top(&ast_nodes_stack).type.ast_tree;
                return ERR_OK;
            }
            /* As I said, in other cases $ on stack and $ as input token isn't correct */
            return error_report(ERR_SYNTAX, token->line, token->column);
        }

        /* Get marker from precedence table */
        PrecedenceMarker marker = precedence_table[stack_top][input];

        /* based on the received marker, it will decide what to do next */
        switch (marker) {
        case (M_SHIFT):
            marker_shift(&precedence_stack, &ast_nodes_stack, *token);
            CHECK(advance());
            break;
        case (M_EQ):
            marker_equal(&precedence_stack, *token);
            CHECK(advance());
            break;
        case (M_REDUCE):
            if (!marker_reduce(&precedence_stack, &ast_nodes_stack)) {
                return error_report(ERR_SYNTAX, token->line, token->column);
            }
            break;
        case (M_X):
            return error_report(ERR_SYNTAX, token->line, token->column);
        }
    }
    return ERR_OK;
}

/**
 * @brief Shift marker action(routine)
 * @details Change last terminal, for example, a on a<, push next symbol
 * @param precedence_stack - Stack structure for precedence SA
 * @param ast_node_stack - Stack structure for AST build
 * @param token - Input token from scanner
 */
static void marker_shift(ADTStack* precedence_stack, ADTStack* ast_node_stack, Token token) {

    /* Insert shift marker after first terminal*/
    SData shift_marker;
    shift_marker.symbol = S_MARKER;
    shift_marker.type.marker = M_SHIFT;
    insert_precedence_marker(precedence_stack, shift_marker, first_token_occurence(precedence_stack) + 1);

    /* If we get identifier or literal - we can do a leaf*/
    if (token_to_precedence_terminal(token.type) == TERM_ID) {
        /* Create leaf */
        SData ast_node;
        ast_node.symbol = S_ASTNODE;
        ast_node.type.ast_tree = ast_psa_leaf(&token);
        push_stack(ast_node_stack, ast_node);
    }

    /* Push new token on stack*/
    push_stack(precedence_stack, token_as_stack_elem(token));
}

/**
 * @brief Equal marker action(routine)
 * @param precedence_stack - Stack structure for precedence SA
 * @param token - Input token from scanner
 */
static void marker_equal(ADTStack* precedence_stack, Token token) {
    /* Just push new token on a stack*/
    push_stack(precedence_stack, token_as_stack_elem(token));
}

/**
 * @brief Reduce marker action
 * @param precedence_stack - Stack structure for precedence SA
 * @param ast_node_stack - Stack structure for AST build
 * @return false - error in rule application(corresponding rule wasn't found)
 *         true - rule was successfully applied
 *
 * Use of AI:
 * AI suggested how to "brute force" rules as a concept
 */
static bool marker_reduce(ADTStack* precedence_stack, ADTStack* ast_node_stack) {

    /* Find the nearest shift marker from the stack top; it marks the
     * left boundary of the handle to be reduced.
     * In that case I start handle from first shift_marker occurrence
     * handle_start = shift_position + 1, because shift isn't part of rules
     * I do increment here to avoid + 1 as a magic constant*/
    int marker_position = find_first_shift(precedence_stack);
    if (marker_position < 0) {
        return false;
    }
    int handle_start = marker_position + 1;

    /* Just for comfortable handle and compare length of part in < > and length of rule
     * That must be as:
     *
     *      STACK = [ ... , ... , ..., ..., ..., ..., ...]
     *                              ^                   ^
     *                              |                   |
     *                         handle_start       Stack_top_idx
     *
     * and I can find length of handle part
     */
    int handle_len = precedence_stack->top - handle_start;

    /* That cycle do "brute" matching rule and handle part
     * That possible to do "sizeof(precedence_rule_table) / sizeof(precedence_rule_table[0])"
     * instead of using magic number NUM_OF_RULE but I think that hard to read
     */
    for (int rule_index = 0; rule_index < NUM_OF_RULE; rule_index++) {
        const PrecedenceRule* rule = &precedence_rule_table[rule_index];

        /* There aren't reasons to check rules that shorter than handle part*/
        if (rule->len != handle_len) {
            continue;
        }

        /* variable "matches" declared in cycle, because we check each rule for a match individually,
         * stopping at the first match(two or more matches can't happen)*/
        bool matches = true;

        /* If at least one handle symbol doesn't fit to any rule - handle part doesn't belong to our
         * grammars*/
        for (int i = 0; i < rule->len; i++) {
            if (!matches_rule_symbol(precedence_stack->items[handle_start + i], rule->gram_arr[i])) {
                matches = false;
                break;
            }
        }
        /* If we find the correct rule for handle part - as was on lectures
         * Erase all stack cells from shift marker to top and push E
         */
        if (matches) {

            /* Do AST build operation if it can */
            ast_operation(precedence_stack, ast_node_stack, rule_index, handle_start);

            /* Create new elem of stack to apply rule - expression, E*/
            SData exp;
            exp.symbol = S_NONTERMINAL;

            /* Erase part of stack */
            precedence_stack->top = --handle_start;

            push_stack(precedence_stack, exp);

            return true;
        }
    }

    return false;
}

/**
 * @brief Conducts AST subtree build operation
 *
 * @param precedence_stack - Stack structure for precedence SA. Contain binary operators
 * @param ast_node_stack - Stack structure for AST nodes. Contain intermediate result of subtree building
 * @param rule_index - num of rule of applied rule
 * @param handle_start - stack index of handle start
 */
static void ast_operation(ADTStack* precedence_stack, ADTStack* ast_node_stack, RuleIndex rule_index,
                          int handle_start) {
    switch (rule_index) {
    case RULE_UNIT: {
        /* Create leaf with UNIT value */
        push_node(ast_node_stack, ast_make_leaf(AST_UNIT, NO_POS, NO_POS, TOKEN_UNIT, ""));
        break;
    }
    case RULE_UNARY: {
        /* Pop from stack node for unary operation */
        ASTNode* node = get_stack_top(ast_node_stack).type.ast_tree;
        pop_stack(ast_node_stack);
        /* Push unary minus node on stack */
        push_node(ast_node_stack, ast_make_unary_tree(TOKEN_UNARY_MINUS, node));
        break;
    }
    /* For all binary operations */
    case RULE_EQUAL:
    case RULE_COMPARE:
    case RULE_MUL:
    case RULE_ADD: {
        /* Pop from stack two nodes in case binary operation */
        ASTNode* right = get_stack_top(ast_node_stack).type.ast_tree;
        pop_stack(ast_node_stack);
        ASTNode* left = get_stack_top(ast_node_stack).type.ast_tree;
        pop_stack(ast_node_stack);
        TokenTypes operator = precedence_stack->items[handle_start + 1].type.token;
        /* New created node push into stack */
        push_node(ast_node_stack, ast_make_binary_tree(operator, left, right));
        break;
    }
    default:
        break;
    }
}
