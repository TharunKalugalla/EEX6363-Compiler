// ast.h
#ifndef AST_H
#define AST_H
#include <stdio.h>

typedef enum {
  NK_Program, NK_Class, NK_Impl, NK_FuncDef, NK_Block,
  NK_If, NK_While, NK_Return, NK_Assign, NK_Call,
  NK_Var, NK_Index, NK_BinOp, NK_UnOp,
  NK_IntLit, NK_FloatLit, NK_Param, NK_Type, NK_AttrDecl, NK_LocalDecl
} NodeKind;

typedef enum { TY_Int, TY_Float, TY_Void, TY_Class/*by name*/, TY_Unknown } TypeTag;

typedef struct Node {
  NodeKind kind;
  int line, col;         // from scanner
  TypeTag type;          // filled in pass 2
  const char *name;      // for IDs / type names / function names
  const char *op;        // for operators like "+","*","==","not"
  struct Node **child;   // dynamic array of children
  int nchild, cap;
} Node;

Node* ast_new(NodeKind k, int line, int col);
Node* ast_leaf_id(NodeKind k, int line, int col, const char *name);
Node* ast_leaf_op(NodeKind k, int line, int col, const char *op);
Node* ast_leaf_int(int line, int col, const char *lexeme);
Node* ast_leaf_float(int line, int col, const char *lexeme);
void  ast_add(Node *p, Node *c);
void  ast_print(Node *n, int indent, FILE *out);   // pretty-print
void  ast_free(Node *n);

#endif