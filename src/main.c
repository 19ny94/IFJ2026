/**
 * @file main.c
 * @brief Entry point of the compiler, connects all parts together
 * @details Source program is read from standard input and the exit status
 *          of the compiler is the error code defined by the assignment.
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-11-09
 */

#include "error.h"
#include "parser.h"
#include "scanner.h"
#include <stdio.h>

int main(void) {

    /* Scanner keeps only a pointer to its buffer, so the buffer must live here */
    DynamicBuffer buffer;
    Scanner scanner;
    scanner.buffer = &buffer;

    /* Source program comes from stdin, e.g. ./ifj26 < program.scala */
    scanner_init(&scanner, stdin);

    /* Parser drives the whole compilation and asks scanner for tokens */
    ERROR_CODE result = parse_program(&scanner);

    /* Free scanner allocated memory*/
    scanner_free(&scanner);

    /* Error codes are exit codes defined by the assignment */
    return result;
}
