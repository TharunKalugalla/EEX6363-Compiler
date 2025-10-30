// symtab.c
#include "symtab.h"
#include <stdlib.h>
#include <string.h>

static unsigned h(const char *s){
  unsigned v=1469598101u;
  for(; *s; ++s){ v ^= (unsigned char)*s; v *= 16777619u; }
  return v;
}
static Symbol* newsym(const char *n, SymKind k, int ar, int ln, int col){
  Symbol *x = (Symbol*)calloc(1,sizeof(Symbol));
  x->name = n ? strcpy((char*)malloc(strlen(n)+1), n) : NULL;
  x->kind = k; x->arity = ar; x->line = ln; x->col = col;
  return x;
}

Scope* scope_push(Scope *parent){
  Scope *s = (Scope*)calloc(1,sizeof(Scope));
  s->parent = parent; s->nbuckets = 211; s->level = parent? parent->level+1 : 0;
  s->buckets = (Symbol**)calloc(s->nbuckets,sizeof(Symbol*));
  return s;
}
Scope* scope_pop(Scope *s){ return s? s->parent : NULL; }

Symbol* sym_insert(Scope *s, const char *name, SymKind k, int arity, int line, int col, int *is_dup){
  if(is_dup) *is_dup = 0;
  Symbol *exists = sym_lookup_here(s, name);
  if (exists){ if(is_dup) *is_dup = 1; return exists; }
  unsigned idx = h(name) % s->nbuckets;
  Symbol *x = newsym(name,k,arity,line,col);
  x->next = s->buckets[idx];
  s->buckets[idx] = x;
  return x;
}
Symbol* sym_lookup_here(Scope *s, const char *name){
  if(!s) return NULL;
  unsigned idx = h(name) % s->nbuckets;
  for(Symbol *p=s->buckets[idx]; p; p=p->next)
    if (strcmp(p->name,name)==0) return p;
  return NULL;
}
Symbol* sym_lookup(Scope *s, const char *name){
  for(Scope *t=s; t; t=t->parent){
    Symbol *x = sym_lookup_here(t,name);
    if (x) return x;
  }
  return NULL;
}

static const char* sk(SymKind k){
  switch(k){
    case SYM_Class: return "class";
    case SYM_Func:  return "func";
    case SYM_Var:   return "var";
    case SYM_Attr:  return "attr";
    case SYM_Param: return "param";
    case SYM_TypeName: return "type";
    default: return "sym";
  }
}

void symtab_dump(Scope *s, FILE *out, int indent){
  if (!s) return;
  for(int i=0;i<indent;i++) fputc(' ',out);
  fprintf(out, "Scope level %d\n", s->level);
  for(int b=0;b<s->nbuckets;b++){
    for(Symbol *p=s->buckets[b]; p; p=p->next){
      for(int i=0;i<indent+2;i++) fputc(' ',out);
      fprintf(out, "%s %s", sk(p->kind), p->name?p->name:"(anon)");
      if (p->kind==SYM_Func) fprintf(out, " arity=%d", p->arity);
      fprintf(out, " @%d:%d\n", p->line, p->col);
    }
  }
  symtab_dump(s->parent, out, indent); // print parent after, to show nesting chain (top-down alternative is also fine)
}

void symtab_free(Scope *s){
  if(!s) return;
  for(int b=0;b<s->nbuckets;b++){
    for(Symbol *p=s->buckets[b]; p; ){
      Symbol *n = p->next;
      free((char*)p->name);
      free(p);
      p = n;
    }
  }
  free(s->buckets);
  free(s);
}