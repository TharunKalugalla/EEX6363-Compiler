// ast.c
#include "ast.h"
#include <stdlib.h>
#include <string.h>

static char* sdup(const char* s){ return s ? strcpy(malloc(strlen(s)+1), s) : NULL; }

Node* ast_new(NodeKind k, int line, int col){
  Node *n = calloc(1, sizeof(Node));
  n->kind = k; n->line = line; n->col = col; n->type = TY_Unknown;
  n->cap = 4; n->child = calloc(n->cap, sizeof(Node*));
  return n;
}
Node* ast_leaf_id(NodeKind k, int line, int col, const char *name){
  Node *n = ast_new(k, line, col); n->name = sdup(name); return n;
}
Node* ast_leaf_op(NodeKind k, int line, int col, const char *op){
  Node *n = ast_new(k, line, col); n->op = sdup(op); return n;
}
Node* ast_leaf_int(int line, int col, const char *lex){ return ast_leaf_id(NK_IntLit, line, col, lex); }
Node* ast_leaf_float(int line, int col, const char *lex){ return ast_leaf_id(NK_FloatLit, line, col, lex); }

void ast_add(Node *p, Node *c){
  if(!p || !c) return;
  if (p->nchild == p->cap){
    p->cap *= 2; p->child = realloc(p->child, p->cap*sizeof(Node*));
  }
  p->child[p->nchild++] = c;
}

static const char* kname(NodeKind k){
  switch(k){
    case NK_Program: return "Program"; case NK_Class: return "Class";
    case NK_Impl: return "Implement"; case NK_FuncDef: return "FuncDef";
    case NK_Block: return "Block"; case NK_If: return "If";
    case NK_While: return "While"; case NK_Return: return "Return";
    case NK_Assign: return "Assign"; case NK_Call: return "Call";
    case NK_Var: return "Var"; case NK_Index: return "Index";
    case NK_BinOp: return "BinOp"; case NK_UnOp: return "UnOp";
    case NK_IntLit: return "IntLit"; case NK_FloatLit: return "FloatLit";
    case NK_Param: return "Param"; case NK_Type: return "Type";
    case NK_AttrDecl: return "AttrDecl"; case NK_LocalDecl: return "LocalDecl";
    default: return "Node";
  }
}

void ast_print(Node *n, int indent, FILE *out){
  if(!n) return;
  for(int i=0;i<indent;i++) fputc(' ', out);
  fprintf(out, "%s", kname(n->kind));
  if(n->name) fprintf(out, " name=%s", n->name);
  if(n->op)   fprintf(out, " op=%s", n->op);
  fprintf(out, " @%d:%d\n", n->line, n->col);
  for(int i=0;i<n->nchild;i++) ast_print(n->child[i], indent+2, out);
}

void ast_free(Node *n){
  if(!n) return;
  for(int i=0;i<n->nchild;i++) ast_free(n->child[i]);
  free((char*)n->name); free((char*)n->op); free(n->child); free(n);
}