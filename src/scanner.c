/**
 * @file scanner.c
 * @brief Implementation file of scanner
 * @details This module reads the input stream of characters and converts
 *         it into a sequence of lexemes (tokens). Its operation is based on
 *         a deterministic finite automaton (DFA) that recognizes keywords,
 *         identifiers, numeric and string literals, as well as operators.
 *c
 * @author Kuzmichov Illia <xkuzmii00@stud.fit.vut.cz>
 * @date 2026-10-26
 */
#include "scanner.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char* data;
    size_t length;
    size_t capacity;
} DynamicBuffer;
/**
 * @brief dynamic buffer initialization function
 */
static bool string_init(DynamicBuffer* buffer) {
    buffer->data = malloc(MIN_BUFFER_SIZE);
    if (buffer->data == NULL) { // if malloc fails
        return false;
    }
    buffer->length = 0;
    buffer->data[0] = '\0'; // Add a terminating character to make it easier to clear the string
    buffer->capacity = MIN_BUFFER_SIZE;
    return true;
}
/**
 * @brief adding the symbol to the dynamic buffer
 */
static bool string_append(DynamicBuffer* buffer, char symbol) {
    if (buffer->length + 1 >=
        buffer->capacity) { // if our buffer becoming bigger than capacity of it
        char*
            copy; // to avoid memory leak, because if we are doing realloc without it- in case of
                  // failed realloc We lose our previous memory block and cannot clear it with free
        copy = realloc(buffer->data,
                       buffer->capacity *
                           2); // we're doubling its size, since that's the best way to increase
        if (copy == NULL) {
            return false;
        }
        buffer->data = copy;
        buffer->capacity *= 2; // increasing the capacity
    }
    buffer->data[buffer->length] = symbol; // adding the symbol to buffer
    buffer->length++;                      // increasing the lenght
    buffer->data[buffer->length] = '\0';   // terminating symbol at the and
    return true;
}
/**
 * @brief clearing the string
 */
static void string_clear(DynamicBuffer* buffer) {
    buffer->length = 0;
    buffer->data[buffer->length] = '\0'; // termining symbol at the start
}
/**
 * @brief free up memory
 */
static void string_free(DynamicBuffer* buffer) {
    buffer->capacity = 0;
    string_clear(buffer);
    free(buffer->data);
}
int main(int argc, char* argv[]) { return 0; }