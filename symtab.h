// symtab.h
#ifndef SYMTAB_H
#define SYMTAB_H
#include "ast.h"
#include <stdio.h>

typedef enum { SYM_Class, SYM_Func, SYM_Var, SYM_Attr, SYM_Param, SYM_TypeName } SymKind;

typedef struct Symbol {
  const char *name;
  SymKind kind;
  int arity;        // for functions (number of params), else 0
  int line, col;    // where declared
  struct Symbol *next; // hash chain
} Symbol;

typedef struct Scope {
  struct Scope *parent;
  Symbol **buckets;
  int nbuckets;
  int level;
} Scope;

Scope* scope_push(Scope *parent);
Scope* scope_pop(Scope *s);
Symbol* sym_insert(Scope *s, const char *name, SymKind k, int arity, int line, int col, int *is_dup);
Symbol* sym_lookup_here(Scope *s, const char *name);
Symbol* sym_lookup(Scope *s, const char *name);
void    symtab_dump(Scope *s, FILE *out, int indent);
void    symtab_free(Scope *s);

#endif