// sema.h
#ifndef SEMA_H
#define SEMA_H
#include "ast.h"
#include "symtab.h"
#include <stdio.h>

typedef struct {
  FILE *err;
  int  nerr;
  const char *curFuncName;
  int  curFuncParams; // for quick arity notes
} SemaCtx;

/* Pass 1: build symbol tables and dump */
void build_symbols(Node *root, Scope **outGlobals, FILE *symdump);

/* Pass 2: semantic checks; write errors as:
   "<line>:<col> error: message ..." */
void check_semantics(Node *root, Scope *globals, SemaCtx *ctx);

#endif