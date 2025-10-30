// rd_parser.c — LL(1) recursive-descent parser for TMA #3 (AST) + TMA #2 (derivation log)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"   // token enums, YYSTYPE
#include "ast.h"
#include "sema.h"
#include "symtab.h"

YYSTYPE yylval;

int yylex(void);
extern int yylineno;
extern int yycolumn;
extern int yycol_start;   // starting column of the current token
extern char *yytext;

/* -------- Derivation log (TMA #2c) -------- */
static FILE *dfile = NULL;
static void rule(const char *LHS, const char *RHS){
  if (dfile) fprintf(dfile, "%s ⇒ %s\n", LHS, RHS);
}

/* -------- Parser state -------- */
static int lookahead;
static int error_count = 0;

/* ---- token names (for messages) ---- */
static const char* tname(int t){
  switch(t){
    case CLASS: return "class"; case IMPLEMENT: return "implement";
    case FUNC: return "func"; case CONSTRUCTOR: return "constructor";
    case ATTRIBUTE: return "attribute"; case PUBLIC: return "public";
    case PRIVATE: return "private"; case LOCAL: return "local";
    case INTEGER_TYPE: return "integer"; case FLOAT_TYPE: return "float";
    case VOID_TOK: return "void"; case RETURN: return "return";
    case READ: return "read"; case WRITE: return "write";
    case WHILE: return "while"; case IF: return "if"; case THEN: return "then"; case ELSE: return "else";
    case ISA: return "isa";
    case ID: return "ID"; case INT_LIT: return "INT_LIT"; case FLOAT_LIT: return "FLOAT_LIT";
    case LBRACE: return "{"; case RBRACE: return "}"; case LPAREN: return "("; case RPAREN: return ")";
    case LBRACK: return "["; case RBRACK: return "]"; case SEMICOLON: return ";"; case COMMA: return ",";
    case COLON: return ":"; case ASSIGN: return ":="; case ARROW: return "=>";
    case LT: return "<"; case LE: return "<="; case GT: return ">"; case GE: return ">=";
    case EQ: return "=="; case NEQ: return "<>";
    case PLUS: return "+"; case MINUS: return "-"; case TIMES: return "*"; case DIVIDE: return "/";
    case OR: return "or"; case AND: return "and"; case NOT: return "not";
    case 0: return "EOF"; default: return "TOKEN";
  }
}

/* ---- driver ---- */
static void advance(void){ lookahead = yylex(); }
static void syntax_error(const char* where){
  error_count++;
  fprintf(stderr, "[Syntax error] %s at line %d, column %d; saw '%s'\n",
          where, yylineno, yycol_start, yytext ? yytext : "");
}
static void match(int t){ if (lookahead==t) advance(); else syntax_error("match"); }

/* ---- FIRST/FOLLOW helpers (same as before) ---- */
static int FIRST_Type(int t){ return (t==INTEGER_TYPE || t==FLOAT_TYPE || t==ID); }
static int FIRST_Statement(int t){
  switch(t){ case ID: case READ: case WRITE: case WHILE: case RETURN: case LBRACE: case IF: return 1; default: return 0; }
}
static int FOLLOW_VarDeclOrStmt(int t){ return (t==SEMICOLON || t==RBRACE || t==0); }

/* =========================================================
 *                  AST helpers (minimal)
 * ========================================================= */

static Node *AST_ROOT = NULL;

/* current function and block stacks so we can append statements cleanly */
#define MAX_BLOCK_DEPTH 256
static Node *blockStack[MAX_BLOCK_DEPTH];
static int   btop = 0;

static void push_block(Node *b){
  if (btop < MAX_BLOCK_DEPTH) blockStack[btop++] = b;
}
static Node* cur_block(void){ return btop>0 ? blockStack[btop-1] : NULL; }
static Node* pop_block(void){ return btop>0 ? blockStack[--btop] : NULL; }

/* capture an identifier lexeme BEFORE match(ID) (scanner puts yytext there) */
static char* cap_lexeme(void){
  return yytext ? strcpy((char*)malloc(strlen(yytext)+1), yytext) : NULL;
}

/* =========================================================
 *               Forward decls (now returning Node*)
 * ========================================================= */
static Node* Prog(void);
static void  ClassOrImplOrFuncList(Node *prog);
static void  ClassOrImplOrFunc(Node *prog);

static Node* ClassDecl(void);
static Node* ImplDef(void);
static Node* FuncDef(Node **outFuncHeaderNameOpt);

static void  Visibility(void);
static void  MemberDecl(Node *classNode);

static Node* FuncDecl(void);
static Node* FuncHead(char **outName, Node **outRetType);
static Node* FuncBody(void);

static void  AttributeDecl(Node *classNode);
static void  LocalVarDecl(void);
static void  VarDecl(int isLocalOrAttr, Node *attachTo); /* 1=Local,2=Attr,0=standalone */

static void  VarDeclOrStmt(void);
static void  Statement(void);
static void  StatBlock(void);

static void  Type(void);
static void  ReturnType(void);

static void  FParams(Node *funcNode);
static void  AParams(Node *callNode);

static void  ArraySize(Node *varOrParamNode);
static void  Indice(Node *varOrCallVarNode);

static Node* Expr(void);
static Node* RelExpr(void);
static Node* ArithExpr(void);
static Node* Term(void);
static Node* Factor(void);

/* =========================================================
 *                       Parser entry
 * ========================================================= */
int parse(void){
  advance();
  rule("prog","{ classOrImplOrFunc }*");
  AST_ROOT = Prog();
  if (lookahead != 0) syntax_error("end of input");
  return 0;
}

/* =========================================================
 *                   Grammar with AST building
 * ========================================================= */

/* prog → { classOrImplOrFunc }* */
static Node* Prog(void){
  rule("ClassOrImplOrFuncList","{ classOrImplOrFunc }*");
  Node *prog = ast_new(NK_Program, yylineno, yycol_start);
  ClassOrImplOrFuncList(prog);
  return prog;
}

static void ClassOrImplOrFuncList(Node *prog){
  while (lookahead==CLASS || lookahead==IMPLEMENT || lookahead==FUNC || lookahead==CONSTRUCTOR)
    ClassOrImplOrFunc(prog);
}

static void ClassOrImplOrFunc(Node *prog){
  if (lookahead==CLASS){
    rule("classOrImplOrFunc","classDecl");
    Node *c = ClassDecl();
    if (c) ast_add(prog, c);
  } else if (lookahead==IMPLEMENT){
    rule("classOrImplOrFunc","implDef");
    Node *i = ImplDef();
    if (i) ast_add(prog, i);
  } else {
    rule("classOrImplOrFunc","funcDef");
    Node *fn = NULL; Node *tmpNameHolder = NULL; (void)tmpNameHolder;
    fn = FuncDef(NULL);
    if (fn) ast_add(prog, fn);
  }
}

/* classDecl → class id [[ isa id { , id } ]] { { visibility memberDecl } } ; */
static Node* ClassDecl(void){
  rule("classDecl","class id [[ isa id { , id } ]] { { visibility memberDecl } } ;");
  match(CLASS);
  char *cname = cap_lexeme(); match(ID);
  Node *cls = ast_leaf_id(NK_Class, yylineno, yycol_start, cname);
  free(cname);

  if (lookahead==ISA){
    match(ISA);
    char *b = cap_lexeme(); match(ID);
    Node *base = ast_leaf_id(NK_Type, yylineno, yycol_start, b); free(b);
    ast_add(cls, base);
    while (lookahead==COMMA){
      match(COMMA);
      char *b2 = cap_lexeme(); match(ID);
      Node *base2 = ast_leaf_id(NK_Type, yylineno, yycol_start, b2); free(b2);
      ast_add(cls, base2);
    }
  }
  match(LBRACE);
  while (lookahead==PUBLIC || lookahead==PRIVATE){
    Visibility(); MemberDecl(cls);
  }
  match(RBRACE); match(SEMICOLON);
  return cls;
}

/* implDef → implement id { { funcDef } } */
static Node* ImplDef(void){
  rule("implDef","implement id { { funcDef } }");
  match(IMPLEMENT);
  char *cname = cap_lexeme(); match(ID);
  Node *impl = ast_leaf_id(NK_Impl, yylineno, yycol_start, cname); free(cname);
  match(LBRACE);
  while (lookahead==FUNC || lookahead==CONSTRUCTOR){
    Node *fn = FuncDef(NULL);
    if (fn) ast_add(impl, fn);
  }
  match(RBRACE);
  return impl;
}

/* funcDef → funcHead funcBody */
static Node* FuncDef(Node **outFuncHeaderNameOpt){
  rule("funcDef","funcHead funcBody");
  char *fname = NULL; Node *retT = NULL;
  Node *head = FuncHead(&fname, &retT); (void)head;
  Node *body = FuncBody();
  Node *fn = ast_leaf_id(NK_FuncDef, yylineno, yycol_start, fname ? fname : "constructor");
  if (retT) ast_add(fn, retT);
  if (body) ast_add(fn, body);
  free(fname);
  return fn;
}

/* visibility → public | private (no AST needed for minimal pass) */
static void Visibility(void){
  rule("visibility",(lookahead==PUBLIC)?"public":"private");
  if (lookahead==PUBLIC||lookahead==PRIVATE) advance(); else syntax_error("visibility");
}

/* memberDecl → attributeDecl | (funcHead ';' | funcHead funcBody) */
static void MemberDecl(Node *classNode){
  if (lookahead==ATTRIBUTE){
    rule("memberDecl","attributeDecl");
    AttributeDecl(classNode); return;
  }
  if (lookahead==FUNC || lookahead==CONSTRUCTOR){
    rule("memberDecl","func member");
    char *fname = NULL; Node *retT = NULL;
    FuncHead(&fname, &retT);
    if (lookahead==SEMICOLON){
      match(SEMICOLON);
      Node *fnDecl = ast_leaf_id(NK_FuncDef, yylineno, yycol_start, fname?fname:"constructor");
      if (retT) ast_add(fnDecl, retT);
      ast_add(classNode, fnDecl);
    } else if (lookahead==LBRACE){
      Node *body = FuncBody();
      Node *fn = ast_leaf_id(NK_FuncDef, yylineno, yycol_start, fname?fname:"constructor");
      if (retT) ast_add(fn, retT);
      if (body) ast_add(fn, body);
      ast_add(classNode, fn);
    } else syntax_error("member function (expected ';' or '{')");
    free(fname);
    return;
  }
  syntax_error("memberDecl");
}

/* funcDecl → funcHead ; */
static Node* FuncDecl(void){
  rule("funcDecl","funcHead ;");
  char *fname = NULL; Node *retT = NULL;
  FuncHead(&fname,&retT); match(SEMICOLON);
  Node *fn = ast_leaf_id(NK_FuncDef, yylineno, yycol_start, fname?fname:"func");
  if (retT) ast_add(fn, retT);
  free(fname);
  return fn;
}

/* funcHead → func id ( fParams ) => returnType | constructor ( fParams ) */
static Node* FuncHead(char **outName, Node **outRetType){
  if (outName) *outName = NULL;
  if (outRetType) *outRetType = NULL;

  if (lookahead==FUNC){
    rule("funcHead","func id ( fParams ) => returnType");
    match(FUNC);
    char *fname = cap_lexeme(); match(ID);
    Node *fn = ast_leaf_id(NK_FuncDef, yylineno, yycol_start, fname);
    match(LPAREN); FParams(fn); match(RPAREN); match(ARROW);
    /* returnType (simple node) */
    if (lookahead==VOID_TOK){ *outRetType = ast_leaf_id(NK_Type,yylineno,yycol_start,"void"); match(VOID_TOK); }
    else { *outRetType = ast_leaf_id(NK_Type,yylineno,yycol_start,"type"); Type(); }
    if (outName) *outName = fname; else free(fname);
    return fn;
  } else {
    rule("funcHead","constructor ( fParams )");
    match(CONSTRUCTOR);
    Node *fn = ast_leaf_id(NK_FuncDef, yylineno, yycol_start, "constructor");
    match(LPAREN); FParams(fn); match(RPAREN);
    return fn;
  }
}

/* funcBody → { { varDeclOrStmt } } */
static Node* FuncBody(void){
  rule("funcBody","{ { varDeclOrStmt } }");
  match(LBRACE);
  Node *block = ast_new(NK_Block, yylineno, yycol_start);
  push_block(block);
  while (lookahead==LOCAL || FIRST_Statement(lookahead)) VarDeclOrStmt();
  pop_block();
  match(RBRACE);
  return block;
}

/* attributeDecl → attribute varDecl */
static void AttributeDecl(Node *classNode){
  rule("attributeDecl","attribute varDecl");
  match(ATTRIBUTE);
  VarDecl(2, classNode);
}

/* localVarDecl → local varDecl */
static void LocalVarDecl(void){
  rule("localVarDecl","local varDecl");
  match(LOCAL);
  VarDecl(1, NULL);
}

/* VarDecl:
   - attribute decls: id : type { [size] } ;
   - local (type-first):  type id { [size] } ;  */
static void VarDecl(int isLocalOrAttr, Node *attachTo){
  if (lookahead==ID){
    rule("varDecl","id : type { arraySize } ;");
    char *vname = cap_lexeme(); match(ID); match(COLON); Type();
    Node *decl = ast_leaf_id(isLocalOrAttr==2?NK_AttrDecl:NK_LocalDecl, yylineno, yycol_start, vname);
    while (lookahead==LBRACK) ArraySize(decl);
    match(SEMICOLON);
    Node *blk = cur_block();
    if (attachTo) ast_add(attachTo, decl);
    else if (blk) ast_add(blk, decl);
    free(vname);
  } else if (lookahead==INTEGER_TYPE || lookahead==FLOAT_TYPE){
    rule("varDecl","type id { arraySize } ;");
    Type();
    char *vname = cap_lexeme(); match(ID);
    Node *decl = ast_leaf_id(isLocalOrAttr==2?NK_AttrDecl:NK_LocalDecl, yylineno, yycol_start, vname);
    while (lookahead==LBRACK) ArraySize(decl);
    match(SEMICOLON);
    Node *blk = cur_block();
    if (attachTo) ast_add(attachTo, decl);
    else if (blk) ast_add(blk, decl);
    free(vname);
  } else {
    syntax_error("varDecl");
    while (lookahead && lookahead!=SEMICOLON && lookahead!=RBRACE) advance();
    if (lookahead==SEMICOLON) advance();
  }
}

/* varDeclOrStmt → localVarDecl | statement */
static void VarDeclOrStmt(void){
  if (lookahead==LOCAL){
    rule("varDeclOrStmt","localVarDecl");
    LocalVarDecl();
  } else if (FIRST_Statement(lookahead)){
    rule("varDeclOrStmt","statement");
    Statement();
  } else {
    syntax_error("varDeclOrStmt");
    while (lookahead && !FOLLOW_VarDeclOrStmt(lookahead)) advance();
    if (lookahead==SEMICOLON) advance();
  }
}

/* statement → assignStat ; | if (...) then statBlock else statBlock ; | while (...) statBlock ;
              | read ( variable ) ; | write ( expr ) ; | return ( expr ) ; | functionCall ; | block */
static void Statement(void){
  Node *blk = cur_block();

  switch (lookahead){

    case ID: {
      char *name = cap_lexeme(); match(ID);
      if (lookahead == LPAREN) {
        rule("statement","functionCall ;");
        Node *call = ast_leaf_id(NK_Call, yylineno, yycol_start, name);
        match(LPAREN); AParams(call); match(RPAREN); match(SEMICOLON);
        if (blk) ast_add(blk, call);
      } else {
        rule("statement","assignStat ;");
        Node *var = ast_leaf_id(NK_Var, yylineno, yycol_start, name);
        while (lookahead == LBRACK) Indice(var);
        match(ASSIGN);
        Node *rhs = Expr();
        Node *as = ast_new(NK_Assign, yylineno, yycol_start);
        ast_add(as, var); ast_add(as, rhs);
        match(SEMICOLON);
        if (blk) ast_add(blk, as);
      }
      free(name);
    } break;

    case IF: {
      rule("statement","if ( relExpr ) then statBlock else statBlock ;");
      match(IF); match(LPAREN); Node *cond = RelExpr(); match(RPAREN); match(THEN);
      Node *ifNode = ast_new(NK_If, yylineno, yycol_start);
      /* then-block */
      if (lookahead==LBRACE){ StatBlock(); if (blk) ast_add(ifNode, blk->child[blk->nchild-1]); }
      else { StatBlock(); if (blk) ast_add(ifNode, blk->child[blk->nchild-1]); }
      match(ELSE);
      /* else-block */
      if (lookahead==LBRACE){ StatBlock(); if (blk) ast_add(ifNode, blk->child[blk->nchild-1]); }
      else { StatBlock(); if (blk) ast_add(ifNode, blk->child[blk->nchild-1]); }
      /* put cond as first child */
      /* ensure cond is the first child: */
      Node *tmpBlockChild = (ifNode->nchild>0)?ifNode->child[0]:NULL;
      /* re-order: cond, then, else */
      ifNode->nchild = 0;
      ast_add(ifNode, cond);
      if (tmpBlockChild) {
        /* previous then */
        ast_add(ifNode, tmpBlockChild);
        if (ifNode->nchild<3 && blk && blk->nchild>0)
          ast_add(ifNode, blk->child[blk->nchild-1]);
      }
      match(SEMICOLON);
      if (blk) ast_add(blk, ifNode);
    } break;

    case WHILE: {
      rule("statement","while ( relExpr ) statBlock ;");
      match(WHILE); match(LPAREN); Node *cond = RelExpr(); match(RPAREN);
      Node *whileNode = ast_new(NK_While, yylineno, yycol_start);
      ast_add(whileNode, cond);
      StatBlock(); match(SEMICOLON);
      if (blk) {
        /* last added node to block is the block we just parsed */
        ast_add(whileNode, blk->child[blk->nchild-1]);
        ast_add(blk, whileNode);
      }
    } break;

    case READ: {
      rule("statement","read ( variable ) ;  |  read variable ;");
      match(READ);
      Node *call = ast_leaf_id(NK_Call, yylineno, yycol_start, "read");
      if (lookahead == LPAREN) {
        match(LPAREN);
        char *v = cap_lexeme(); match(ID);
        Node *var = ast_leaf_id(NK_Var, yylineno, yycol_start, v); free(v);
        while (lookahead == LBRACK) Indice(var);
        ast_add(call, var);
        match(RPAREN);
      } else {
        char *v = cap_lexeme(); match(ID);
        Node *var = ast_leaf_id(NK_Var, yylineno, yycol_start, v); free(v);
        while (lookahead == LBRACK) Indice(var);
        ast_add(call, var);
      }
      match(SEMICOLON);
      if (blk) ast_add(blk, call);
    } break;

    case WRITE: {
      rule("statement","write ( expr ) ;  |  write expr ;");
      match(WRITE);
      Node *call = ast_leaf_id(NK_Call, yylineno, yycol_start, "write");
      if (lookahead == LPAREN) { match(LPAREN); Node *e = Expr(); match(RPAREN); ast_add(call, e); }
      else { Node *e = Expr(); ast_add(call, e); }
      match(SEMICOLON);
      if (blk) ast_add(blk, call);
    } break;

    case RETURN: {
      rule("statement","return ( expr ) ;  |  return expr ;");
      match(RETURN);
      Node *ret = ast_new(NK_Return, yylineno, yycol_start);
      if (lookahead == LPAREN) { match(LPAREN); ast_add(ret, Expr()); match(RPAREN); }
      else { ast_add(ret, Expr()); }
      match(SEMICOLON);
      if (blk) ast_add(blk, ret);
    } break;

    case LBRACE: {
      rule("statement","block");
      StatBlock();
      /* StatBlock already appended the block as a node in the current block */
    } break;

    default:
      syntax_error("statement");
      while (lookahead && lookahead != SEMICOLON && lookahead != RBRACE) advance();
      if (lookahead == SEMICOLON) advance();
  }
}

/* statBlock → { { statement } } | statement | ε
   We always materialize a NK_Block node for a '{...}' block and append it to the current block. */
static void StatBlock(void){
  Node *parentBlk = cur_block();
  if (lookahead==LBRACE){
    rule("statBlock","{ { statement } }");
    match(LBRACE);
    Node *block = ast_new(NK_Block, yylineno, yycol_start);
    push_block(block);
    while (FIRST_Statement(lookahead)) Statement();
    pop_block();
    match(RBRACE);
    if (parentBlk) ast_add(parentBlk, block);
  } else if (FIRST_Statement(lookahead)) {
    rule("statBlock","statement");
    /* wrap single statement as a block for uniformity */
    Node *tmpContainer = ast_new(NK_Block, yylineno, yycol_start);
    push_block(tmpContainer);
    Statement();
    pop_block();
    if (parentBlk) ast_add(parentBlk, tmpContainer);
  } else {
    rule("statBlock","ε");
    /* epsilon: no node added */
  }
}

/* type → integer | float | id (no AST node needed here beyond FuncHead’s Type child) */
static void Type(void){
  rule("type","integer | float | id");
  if (lookahead==INTEGER_TYPE || lookahead==FLOAT_TYPE || lookahead==ID) advance();
  else syntax_error("type");
}

/* returnType → type | void */
static void ReturnType(void){
  if (lookahead==VOID_TOK){ rule("returnType","void"); advance(); }
  else { rule("returnType","type"); Type(); }
}

/* fParams → id : type { [size] } { , id : type { [size] } } | ε
   Minimal AST: attach Param nodes under the function node handed in */
static void FParams(Node *funcNode){
  if (lookahead==ID){
    rule("fParams","id : type { arraySize } { , id : type { arraySize } }");
    char *p = cap_lexeme(); match(ID); match(COLON); Type();
    Node *param = ast_leaf_id(NK_Param, yylineno, yycol_start, p); free(p);
    while (lookahead==LBRACK) ArraySize(param);
    if (funcNode) ast_add(funcNode, param);
    while (lookahead==COMMA){
      match(COMMA);
      char *q = cap_lexeme(); match(ID); match(COLON); Type();
      Node *param2 = ast_leaf_id(NK_Param, yylineno, yycol_start, q); free(q);
      while (lookahead==LBRACK) ArraySize(param2);
      if (funcNode) ast_add(funcNode, param2);
    }
  } else {
    rule("fParams","ε");
  }
}

/* aParams → expr { , expr } | ε */
static void AParams(Node *callNode){
  if (lookahead==ID||lookahead==INT_LIT||lookahead==FLOAT_LIT||lookahead==LPAREN||lookahead==NOT||lookahead==PLUS||lookahead==MINUS){
    rule("aParams","expr { , expr }");
    ast_add(callNode, Expr());
    while (lookahead==COMMA){ match(COMMA); ast_add(callNode, Expr()); }
  } else {
    rule("aParams","ε");
  }
}

/* arraySize → [ intLit ] | [ ] */
static void ArraySize(Node *varOrParamNode){
  rule("arraySize","[ intLit ] | [ ]");
  match(LBRACK); if (lookahead==INT_LIT) advance(); match(RBRACK);
  /* keep minimal: we don’t store sizes now */
}

/* indice → [ arithExpr ] : attach as NK_Index under given var node */
static void Indice(Node *varOrCallVarNode){
  rule("indice","[ arithExpr ]");
  match(LBRACK); Node *idx = ArithExpr(); match(RBRACK);
  Node *ix = ast_new(NK_Index, yylineno, yycol_start);
  ast_add(ix, idx);
  ast_add(varOrCallVarNode, ix);
}

/* ---- expressions (LL(1), left-recursion removed) ---- */
static Node* Expr(void){ rule("expr","relExpr"); return RelExpr(); }

static Node* RelExpr(void){
  rule("relExpr","arithExpr ( relOp arithExpr )?");
  Node *lhs = ArithExpr();
  if (lookahead==LT||lookahead==LE||lookahead==GT||lookahead==GE||lookahead==EQ||lookahead==NEQ){
    char *op = cap_lexeme(); advance();
    Node *rhs = ArithExpr();
    Node *bin = ast_leaf_op(NK_BinOp, yylineno, yycol_start, op); free(op);
    ast_add(bin, lhs); ast_add(bin, rhs);
    return bin;
  }
  return lhs;
}

static Node* ArithExpr(void){
  rule("arithExpr","term { ( + | - | or ) term }");
  Node *t = Term();
  while (lookahead==PLUS||lookahead==MINUS||lookahead==OR){
    char *op = cap_lexeme(); advance();
    Node *rhs = Term();
    Node *bin = ast_leaf_op(NK_BinOp, yylineno, yycol_start, op); free(op);
    ast_add(bin, t); ast_add(bin, rhs);
    t = bin;
  }
  return t;
}

static Node* Term(void){
  rule("term","factor { ( * | / | and ) factor }");
  Node *f = Factor();
  while (lookahead==TIMES||lookahead==DIVIDE||lookahead==AND){
    char *op = cap_lexeme(); advance();
    Node *rhs = Factor();
    Node *bin = ast_leaf_op(NK_BinOp, yylineno, yycol_start, op); free(op);
    ast_add(bin, f); ast_add(bin, rhs);
    f = bin;
  }
  return f;
}

static Node* Factor(void){
  rule("factor","variable | functionCall | intLit | floatLit | ( arithExpr ) | not factor | sign factor");

  if (lookahead==NOT){
    match(NOT);
    Node *u = ast_leaf_op(NK_UnOp, yylineno, yycol_start, "not");
    ast_add(u, Factor()); return u;
  } else if (lookahead==PLUS||lookahead==MINUS){
    char *op = cap_lexeme(); advance();
    Node *u = ast_leaf_op(NK_UnOp, yylineno, yycol_start, op); free(op);
    ast_add(u, Factor()); return u;
  } else if (lookahead==INT_LIT){
    Node *n = ast_leaf_int(yylineno, yycol_start, yytext); advance(); return n;
  } else if (lookahead==FLOAT_LIT){
    Node *n = ast_leaf_float(yylineno, yycol_start, yytext); advance(); return n;
  } else if (lookahead==LPAREN){
    match(LPAREN); Node *e = ArithExpr(); match(RPAREN); return e;
  } else if (lookahead==ID){
    char *name = cap_lexeme(); match(ID);
    if (lookahead==LPAREN){
      Node *c = ast_leaf_id(NK_Call, yylineno, yycol_start, name);
      match(LPAREN); AParams(c); match(RPAREN); free(name); return c;
    } else {
      Node *v = ast_leaf_id(NK_Var, yylineno, yycol_start, name);
      while (lookahead==LBRACK) Indice(v);
      free(name); return v;
    }
  } else {
    syntax_error("factor"); advance(); return ast_new(NK_IntLit, yylineno, yycol_start);
  }
}

/* =========================================================
 *                      main (I/O)
 * ========================================================= */
int main(void){
  dfile = fopen("derivation.txt","w");
  if(!dfile){ perror("derivation.txt"); return 2; }

  int rc = parse();

  fclose(dfile);

  /* dump AST */
  FILE *af = fopen("ast.txt","w");
  if (af){ ast_print(AST_ROOT, 0, af); fclose(af); }

    /* -------- TMA #3: Pass 1 (symbols) + Pass 2 (semantics) -------- */
  FILE *sf = fopen("symtab.txt","w");
  Scope *globals = NULL;
  build_symbols(AST_ROOT, &globals, sf);
  if (sf) fclose(sf);

  SemaCtx C = {0};
  C.err = fopen("sem_errors.txt","w");
  check_semantics(AST_ROOT, globals, &C);
  if (C.err) fclose(C.err);

  /* keep previous Accepted/Rejected printout */

  if (error_count==0) { fprintf(stderr, "Accepted.\n"); return rc; }
  fprintf(stderr, "Rejected with %d error(s).\n", error_count);
  return 1;
}