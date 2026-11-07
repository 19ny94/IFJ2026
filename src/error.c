/**
 * @file error.c
 * @brief Error reporting of the compiler
 * @details Maps error codes to messages and prints them to stderr.
 *
 * @author Andreichenko Oleksandr <xandreo00@stud.fit.vut.cz>
 * @date 2026-10-28
 */

#include "error.h"
#include "scanner.h"
#include <stdio.h>

const char* error_message(ERROR_CODE errnum) {
    switch (errnum) {
    case ERR_OK:
        return "";
    case ERR_LEXICAL:
        return "Chyba v programu v rámci lexikální analýzy";
    case ERR_SYNTAX:
        return "Chyba v programu v rámci syntaktické analýzy";
    case ERR_UNDEFINED:
        return "Sémantická chyba – použití nedefinované funkce, proměnné nebo typu";
    case ERR_REDEFINITION:
        return "Sémantická chyba – nepovolená redefinice funkce, proměnné, typu";
    case ERR_CALL_ARGS:
        return "Sémantická chyba – nesprávný počet nebo typ argumentů při volání funkce";
    case ERR_TYPE:
        return "Sémantická chyba typové kompatibility nebo odvození typu";
    case ERR_READONLY_WRITE:
        return "Sémantická chyba – pokus o zápis do nemodifikovatelné proměnné";
    case ERR_SEMANTIC_OTHER:
        return "Ostatní sémantické chyby";
    case ERR_INTERNAL:
        return "Interní chyba překladače";
    default:
        return "Neznámá chyba";
    }
}

ERROR_CODE error_report(ERROR_CODE errnum, int line, int column) {

    if (line <= 0) {
        fprintf(stderr, "%s\n", error_message(errnum));
    } else {
        fprintf(stderr, "%d:%d - %s\n", line, column, error_message(errnum));
    }

    return errnum;
}
