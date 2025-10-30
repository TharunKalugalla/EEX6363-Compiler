// sema.c
#include "sema.h"
#include <string.h>
#include <stdlib.h>

/* --- helpers --- */
static void sem_error(SemaCtx *C, int ln, int col, const char *msg, const char *name){
  C->nerr++;
  if (C->err){
    if (name) fprintf(C->err, "%d:%d error: %s '%s'\n", ln, col, msg, name);
    else      fprintf(C->err, "%d:%d error: %s\n", ln, col, msg);
  }
}
static Symbol* insert_or_dup(Scope *S, const char *name, SymKind k, int ar, int ln, int col, SemaCtx *C){
  int dup = 0;
  Symbol *sym = sym_insert(S, name, k, ar, ln, col, &dup);
  if (dup) sem_error(C, ln, col, "duplicate declaration", name);
  return sym;
}

/* --- PASS 1: build symbol tables --- */
static void build_in_scope(Node *n, Scope **Sc, SemaCtx *C);

void build_symbols(Node *root, Scope **outGlobals, FILE *symdump){
  SemaCtx tmp = {0}; // silent (no errors on pass 1)
  Scope *G = scope_push(NULL);
  build_in_scope(root, &G, &tmp);
  if (symdump) symtab_dump(G, symdump, 0);
  *outGlobals = G;
}

static void build_block(Node *blk, Scope **Sc, SemaCtx *C){
  Scope *S = scope_push(*Sc);
  for (int i=0;i<blk->nchild;i++){
    build_in_scope(blk->child[i], &S, C);
  }
  *Sc = scope_pop(S);
}

static void build_in_scope(Node *n, Scope **Sc, SemaCtx *C){
  if (!n) return;
  switch(n->kind){

    case NK_Program:
      for (int i=0;i<n->nchild;i++) build_in_scope(n->child[i], Sc, C);
      break;

    case NK_Class:
      insert_or_dup(*Sc, n->name, SYM_Class, 0, n->line, n->col, C);
      /* members are attached as children (AttrDecl, FuncDef) */
      for (int i=0;i<n->nchild;i++) build_in_scope(n->child[i], Sc, C);
      break;

    case NK_Impl:
      /* You can insert an impl symbol if needed; not required for basic pass */
      for (int i=0;i<n->nchild;i++) build_in_scope(n->child[i], Sc, C);
      break;

    case NK_FuncDef: {
      int arity = 0;
      for (int i=0;i<n->nchild;i++) if (n->child[i]->kind==NK_Param) arity++;
      insert_or_dup(*Sc, n->name, SYM_Func, arity, n->line, n->col, C);

      /* enter function scope: params & body */
      Scope *S = scope_push(*Sc);
      /* params first */
      for (int i=0;i<n->nchild;i++){
        Node *c = n->child[i];
        if (c->kind==NK_Param)
          insert_or_dup(S, c->name, SYM_Param, 0, c->line, c->col, C);
      }
      /* then body/blocks */
      for (int i=0;i<n->nchild;i++){
        Node *c = n->child[i];
        if (c->kind==NK_Block) build_block(c, &S, C);
      }
      *Sc = scope_pop(S);
    } break;

    case NK_AttrDecl:
      insert_or_dup(*Sc, n->name, SYM_Attr, 0, n->line, n->col, C);
      break;

    case NK_LocalDecl:
      insert_or_dup(*Sc, n->name, SYM_Var, 0, n->line, n->col, C);
      break;

    case NK_Block:
      build_block(n, Sc, C);
      break;

    default:
      /* other nodes: traverse */
      for (int i=0;i<n->nchild;i++) build_in_scope(n->child[i], Sc, C);
  }
}

/* --- PASS 2: semantic checks (basic set) --- */

static Symbol* resolve(Scope *S, const char *name){
  return sym_lookup(S, name);
}

/* check expressions: ensure IDs are declared; check call arity */
static void check_expr(Node *e, Scope *S, SemaCtx *C);

static void check_stmt(Node *s, Scope **Sc, SemaCtx *C){
  if (!s) return;
  switch(s->kind){
    case NK_Assign: {
      if (s->nchild>=1 && s->child[0] && s->child[0]->kind==NK_Var){
        Node *v = s->child[0];
        if (!resolve(*Sc, v->name)) sem_error(C, v->line, v->col, "undeclared variable", v->name);
      }
      if (s->nchild>=2) check_expr(s->child[1], *Sc, C);
    } break;

    case NK_Call: {
      Symbol *f = resolve(*Sc, s->name);
      if (!f) { sem_error(C, s->line, s->col, "call to undeclared function", s->name); }
      else if (f->kind==SYM_Func){
        int nargs = s->nchild;
        if (nargs != f->arity)
          sem_error(C, s->line, s->col, "function arity mismatch for", s->name);
      }
      for (int i=0;i<s->nchild;i++) check_expr(s->child[i], *Sc, C);
    } break;

    case NK_Return:
      if (s->nchild>=1) check_expr(s->child[0], *Sc, C);
      break;

    case NK_If:
    case NK_While:
      for (int i=0;i<s->nchild;i++){
        if (i==0) check_expr(s->child[i], *Sc, C);  // condition
        else {
          Scope *B = scope_push(*Sc);
          /* child[i] is a Block */
          for (int k=0;k<s->child[i]->nchild;k++)
            check_stmt(s->child[i]->child[k], &B, C);
          *Sc = scope_pop(B);
        }
      }
      break;

    case NK_Block: {
      Scope *B = scope_push(*Sc);
      for (int i=0;i<s->nchild;i++) check_stmt(s->child[i], &B, C);
      *Sc = scope_pop(B);
    } break;

    default:
      /* ignore others here */
      break;
  }
}

static void check_expr(Node *e, Scope *S, SemaCtx *C){
  if (!e) return;
  switch(e->kind){
    case NK_Var:
      if (!resolve(S, e->name))
        sem_error(C, e->line, e->col, "undeclared variable", e->name);
      break;

    case NK_Call: {
      Symbol *f = resolve(S, e->name);
      if (!f) { sem_error(C, e->line, e->col, "call to undeclared function", e->name); }
      else if (f->kind==SYM_Func){
        int nargs = e->nchild;
        if (nargs != f->arity)
          sem_error(C, e->line, e->col, "function arity mismatch for", e->name);
      }
      for (int i=0;i<e->nchild;i++) check_expr(e->child[i], S, C);
    } break;

    case NK_Index:
    case NK_BinOp:
    case NK_UnOp:
      for (int i=0;i<e->nchild;i++) check_expr(e->child[i], S, C);
      break;

    default:
      /* literals etc. ok */
      break;
  }
}

static void check_walk(Node *n, Scope **Sc, SemaCtx *C){
  if (!n) return;
  switch(n->kind){

    case NK_Program:
      for (int i=0;i<n->nchild;i++) check_walk(n->child[i], Sc, C);
      break;

    case NK_Class:
      for (int i=0;i<n->nchild;i++) check_walk(n->child[i], Sc, C);
      break;

    case NK_FuncDef: {
      Symbol *fsym = sym_lookup_here(*Sc, n->name); // should exist
      C->curFuncName = n->name;
      C->curFuncParams = fsym ? fsym->arity : 0;

      Scope *F = scope_push(*Sc);
      /* params as declarations in this scope */
      for (int i=0;i<n->nchild;i++)
        if (n->child[i]->kind==NK_Param)
          insert_or_dup(F, n->child[i]->name, SYM_Param, 0, n->child[i]->line, n->child[i]->col, C);
      /* locals are already recorded in build_symbols; we accept re-insertion here to catch dups */
      for (int i=0;i<n->nchild;i++){
        Node *c = n->child[i];
        if (c->kind==NK_LocalDecl)
          insert_or_dup(F, c->name, SYM_Var, 0, c->line, c->col, C);
      }
      /* statements/blocks */
      for (int i=0;i<n->nchild;i++){
        if (n->child[i]->kind==NK_Block){
          Node *blk = n->child[i];
          Scope *B = scope_push(F);
          for (int k=0;k<blk->nchild;k++)
            check_stmt(blk->child[k], &B, C);
          F = scope_pop(B);
        }
      }
      *Sc = scope_pop(F);
    } break;

    default:
      for (int i=0;i<n->nchild;i++) check_walk(n->child[i], Sc, C);
  }
}

void check_semantics(Node *root, Scope *globals, SemaCtx *C){
  Scope *S = globals;
  check_walk(root, &S, C);
}