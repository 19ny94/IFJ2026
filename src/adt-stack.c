/**
 * @file adt-stack.c
 * @brief Stack abstruct data type for syntax automata
 * @detail Implementaion of basic stack functions (IAL references)
 *
 * @author Andreichenko Oleksandr
 * @date 2026-10-09
 */

#include<stdbool.h>
#include<atd-stack.h>

void Init_stack(stack *s){
    s->top = 0;
}

void Push_stack(stack*s, SData data){
   if(!isFull_stack){
	s->dataArray_stack[s->top] = data;
	s->top++;
    }
}

void Pop_stack(stack*s){
    if(!isEmpty_stack){
	s->top--;
    }
}

SData getTop_stack(stack*s){
    return(s->dataArray[s->top-1]);
}

bool isFull_stack(stack*s){
    return (s->top == MAX_STACK);
}

bool isEmpty_stack(stack*s){
    return (s->top > 0);
}
