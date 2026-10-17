/**
 * @file symtable.h
 * @brief AVL tree data structure
 * @detail Declaration of data types and functions needed for an AVL tree
 *
 * @author Sydorenko Yehor <xsydory00@stud.fit.vut.cz>
 * @date 2026-10-17
 */

 typedef struct{

    AVLnode* left;
    AVLnode* right;
    int height
 } AVLnode;

 AVLnode* create()
 void preOrder(AVLnode *root)
 void postOrder(AVLnode *root)
 AVLnode* SearchTree()
 AVLnode* RotateRight(AVLnode *root)
 AVLnode* RotateLeft(AVLnode *root)