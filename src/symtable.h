/**
 * @file symtable.h
 * @brief AVL tree data structure
 * @detail Declaration of data types and functions needed for an AVL tree
 *
 * @author Sydorenko Yehor <xsydory00@stud.fit.vut.cz>
 * @date 2026-10-17
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include "adt-stack.h" // for Scope Stack


 typedef enum {Function_T, Variable_T} what_type_t;

 typedef struct avlnode {
    char* name; // key for the tree

    what_type_t type; //decides whether it's function or variable
    union{
      struct{
         bool is_constant; //is it val or var
         // TODO: implement data types
      } var;
      struct{
         int param_count;
         // TODO: implement parameter types
      } func;
    } data;
    struct avlnode* left;
    struct avlnode* right;
    int height;
 } AVLnode;

//Handling Scopes and Shadowing through a Scope Stack
typedef struct {
   ADTStack scope_stack;
} Symtable;

//SYMTABLE FUNCTIONS
void Symtable_Init(Symtable* table);
void Symtable_Free(Symtable* table);
void Symtable_EnterBlock(Symtable* table); // Pushes a new AVL tree root onto the stack
void Symtable_LeaveBlock(Symtable* table); // Pops and frees the top AVL tree
bool Symtable_Insert(Symtable* table, char* name, what_type_t type); // Inserts into the current scope's tree
AVLnode* Symtable_Lookup(Symtable* table, char* key); // Searches stack from top to bottom (shadowing)

//AVL FUNCTIONS
AVLnode* SearchTree(AVLnode* root, char* key); 
AVLnode* AVL_Insert(AVLnode* root, char* name, what_type_t type, bool* success); 
AVLnode* RotateRight(AVLnode* root);  // Rotation for the AVL
AVLnode* RotateLeft(AVLnode* root);
void FreeTree(AVLnode* root); // Destruction of the tree

#endif
