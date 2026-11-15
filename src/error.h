/**
 * @file error.h
 * @brief Error codes and error handling routines of the compiler
 * @details Defines exit codes returned by the compiler for each
 *          class of error (lexical, syntax, semantic, internal).
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-28
 */

#ifndef ERROR_H
#define ERROR_H

// #include "scanner.h"
typedef struct Scanner scanner_context;
#define NO_POS -1

/** @brief Error codes returned as the compiler exit status. */
typedef enum {
    ERR_OK,      /* no errors, nothing to handle*/
    ERR_LEXICAL, /* bad lexeme, comment or indentation */
    ERR_SYNTAX,  /* bad syntax, missing prolog, broken block structure */

    ERR_UNDEFINED,           /* undefined function/variable/type, missing @main */
    ERR_REDEFINITION,        /* redefinition of function/variable/type */
    ERR_CALL_ARGS,           /* wrong argument count/type, bad @main parameters */
    ERR_TYPE,                /* type compatibility or type inference error */
    ERR_READONLY_WRITE,      /* write to immutable variable or function parameter */
    ERR_SEMANTIC_OTHER = 10, /* other semantic errors (illegal return, non-exhaustive match, zero range step) */

    ERR_INTERNAL = 99, /* internal compiler error (e.g. allocation failure) */
} ErrorCode;

/**
 * @brief return error report
 * @param ERROR_CODE errnum - error number
 *
 * @return const char - massage for print in another error function
 * */
const char* error_message(ErrorCode errnum);

/**
 * @brief Prints the error message to stderr and returns the code.
 *
 * @param errnum Error code to report.
 * @details function can print error position also, if number of line is greater, than 0
 *          in other cases, when it needn't or haven't a opportunity - just make error report
 *
 * These parameters of token were provided by colleague, so
 * i only decided to use it for error place point
 * @param int line - line of error token
 * @param int column - column of error token
 *
 * @return The same error code, so it can be used as `return print_return(...)`.
 */
ErrorCode error_report(ErrorCode errnum, int line, int column);

#endif /* ERROR_H */
