// rd_parser.c — LL(1) recursive-descent parser for TMA #2 with derivation log
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"   // token enums, YYSTYPE

YYSTYPE yylval;

static FILE *dfile = NULL;
static int error_count = 0;

int yylex(void);
extern int yylineno;
extern int yycolumn;
extern int yycol_start;   // starting column of the current token
extern char *yytext;

static int lookahead;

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

static void match(int t){
  if (lookahead==t) advance();
  else syntax_error("match");
}

/* ---- FIRST/FOLLOW helpers ---- */
static int FIRST_Type(int t){ return (t==INTEGER_TYPE || t==FLOAT_TYPE || t==ID); }
static int FIRST_Statement(int t){
  switch(t){ case ID: case READ: case WRITE: case WHILE: case RETURN: case LBRACE: case IF: return 1; default: return 0; }
}
static int FOLLOW_VarDeclOrStmt(int t){ return (t==SEMICOLON || t==RBRACE || t==0); }

/* ---- rule logger ---- */
static void rule(const char *LHS, const char *RHS){
  if (dfile) fprintf(dfile, "%s ⇒ %s\n", LHS, RHS);
}

/* ---- fwd decls ---- */
static void Prog(void); static void ClassOrImplOrFuncList(void); static void ClassOrImplOrFunc(void);
static void ClassDecl(void); static void ImplDef(void); static void FuncDef(void);
static void Visibility(void); static void MemberDecl(void); static void FuncDecl(void); static void FuncHead(void); static void FuncBody(void);
static void AttributeDecl(void); static void LocalVarDecl(void); static void VarDecl(void);
static void VarDeclOrStmt(void); static void Statement(void); static void StatBlock(void);
static void Type(void); static void ReturnType(void);
static void FParams(void); static void AParams(void);
static void ArraySize(void); static void Indice(void);
static void Expr(void); static void RelExpr(void); static void ArithExpr(void); static void Term(void); static void Factor(void);

/* ---- entry ---- */
int parse(void){
  advance();
  rule("prog","{ classOrImplOrFunc }*");
  Prog();
  if (lookahead != 0) syntax_error("end of input");
  return 0;
}

/* ---- grammar ---- */
static void Prog(void){
  rule("ClassOrImplOrFuncList","{ classOrImplOrFunc }*");
  ClassOrImplOrFuncList();
}

static void ClassOrImplOrFuncList(void){
  while (lookahead==CLASS || lookahead==IMPLEMENT || lookahead==FUNC || lookahead==CONSTRUCTOR)
    ClassOrImplOrFunc();
}

static void ClassOrImplOrFunc(void){
  if (lookahead==CLASS){
    rule("classOrImplOrFunc","classDecl");
    ClassDecl();
  } else if (lookahead==IMPLEMENT){
    rule("classOrImplOrFunc","implDef");
    ImplDef();
  } else {
    rule("classOrImplOrFunc","funcDef");
    FuncDef();
  }
}

/* classDecl → class id [[ isa id { , id } ]] { { visibility memberDecl } } ; */
static void ClassDecl(void){
  rule("classDecl","class id [[ isa id { , id } ]] { { visibility memberDecl } } ;");
  match(CLASS); match(ID);
  if (lookahead==ISA){
    rule("opt-isa","isa id { , id }");
    match(ISA); match(ID);
    while (lookahead==COMMA){ match(COMMA); match(ID); }
  } else {
    rule("opt-isa","ε");
  }
  match(LBRACE);
  while (lookahead==PUBLIC || lookahead==PRIVATE){
    rule("member","visibility memberDecl");
    Visibility(); MemberDecl();
  }
  match(RBRACE); match(SEMICOLON);
}

/* implDef → implement id { { funcDef } } */
static void ImplDef(void){
  rule("implDef","implement id { { funcDef } }");
  match(IMPLEMENT); match(ID); match(LBRACE);
  while (lookahead==FUNC || lookahead==CONSTRUCTOR){
    rule("impl-members","funcDef");
    FuncDef();
  }
  match(RBRACE);
}

/* funcDef → funcHead funcBody */
static void FuncDef(void){
  rule("funcDef","funcHead funcBody");
  FuncHead(); FuncBody();
}

/* visibility → public | private */
static void Visibility(void){
  rule("visibility",(lookahead==PUBLIC)?"public":"private");
  if (lookahead==PUBLIC||lookahead==PRIVATE) advance(); else syntax_error("visibility");
}

/* memberDecl → attributeDecl | (funcHead ';' | funcHead funcBody) */
static void MemberDecl(void){
  if (lookahead==ATTRIBUTE){
    rule("memberDecl","attributeDecl");
    AttributeDecl(); return;
  }
  if (lookahead==FUNC || lookahead==CONSTRUCTOR){
    rule("memberDecl","func member");
    FuncHead();
    if (lookahead==SEMICOLON){ rule("funcMemberTail",";"); match(SEMICOLON); }
    else if (lookahead==LBRACE){ rule("funcMemberTail","funcBody"); FuncBody(); }
    else syntax_error("member function (expected ';' or '{')");
    return;
  }
  syntax_error("memberDecl");
}

/* funcDecl → funcHead ; */
static void FuncDecl(void){
  rule("funcDecl","funcHead ;");
  FuncHead(); match(SEMICOLON);
}

/* funcHead → func id ( fParams ) => returnType | constructor ( fParams ) */
static void FuncHead(void){
  if (lookahead==FUNC){
    rule("funcHead","func id ( fParams ) => returnType");
    match(FUNC); match(ID); match(LPAREN); FParams(); match(RPAREN); match(ARROW); ReturnType();
  } else {
    rule("funcHead","constructor ( fParams )");
    match(CONSTRUCTOR); match(LPAREN); FParams(); match(RPAREN);
  }
}

/* funcBody → { { varDeclOrStmt } } */
static void FuncBody(void){
  rule("funcBody","{ { varDeclOrStmt } }");
  match(LBRACE);
  while (lookahead==LOCAL || FIRST_Statement(lookahead)) VarDeclOrStmt();
  match(RBRACE);
}

/* attributeDecl → attribute varDecl */
static void AttributeDecl(void){
  rule("attributeDecl","attribute varDecl");
  match(ATTRIBUTE); VarDecl();
}

/* localVarDecl → local varDecl */
static void LocalVarDecl(void){
  rule("localVarDecl","local varDecl");
  match(LOCAL); VarDecl();
}

/* VarDecl:
   - attribute decls: id : type { [size] } ;
   - local (type-first):  type id { [size] } ;  */
static void VarDecl(void){
  if (lookahead==ID){
    rule("varDecl","id : type { arraySize } ;");
    match(ID); match(COLON); Type();
    while (lookahead==LBRACK) ArraySize();
    match(SEMICOLON);
  } else if (lookahead==INTEGER_TYPE || lookahead==FLOAT_TYPE){
    rule("varDecl","type id { arraySize } ;");
    Type(); match(ID);
    while (lookahead==LBRACK) ArraySize();
    match(SEMICOLON);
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

/* statement → assignStat ; | if ( relExpr ) then statBlock else statBlock ;
              | while ( relExpr ) statBlock ; | read ( variable ) ;
              | write ( expr ) ; | return ( expr ) ; | functionCall ; | block */
static void Statement(void){
  switch (lookahead){

    case ID: {
      /* '(' ⇒ call; else ⇒ assign */
      int sawId = 1;
      match(ID);
      if (lookahead == LPAREN) {
        rule("statement","functionCall ;");
        match(LPAREN); AParams(); match(RPAREN); match(SEMICOLON);
      } else {
        rule("statement","assignStat ;");
        while (lookahead == LBRACK) Indice();
        match(ASSIGN); Expr(); match(SEMICOLON);
      }
      (void)sawId;
    } break;

    case IF:
      rule("statement","if ( relExpr ) then statBlock else statBlock ;");
      match(IF); match(LPAREN); RelExpr(); match(RPAREN); match(THEN);
      StatBlock(); match(ELSE); StatBlock(); match(SEMICOLON);
      break;

    case WHILE:
      rule("statement","while ( relExpr ) statBlock ;");
      match(WHILE); match(LPAREN); RelExpr(); match(RPAREN);
      StatBlock(); match(SEMICOLON);
      break;

    case READ:
      rule("statement","read ( variable ) ;  |  read variable ;");
      match(READ);
      if (lookahead == LPAREN) {
        match(LPAREN);
        match(ID); while (lookahead == LBRACK) Indice();
        match(RPAREN);
      } else {
        match(ID); while (lookahead == LBRACK) Indice();
      }
      match(SEMICOLON);
      break;

    case WRITE:
      rule("statement","write ( expr ) ;  |  write expr ;");
      match(WRITE);
      if (lookahead == LPAREN) { match(LPAREN); Expr(); match(RPAREN); }
      else { Expr(); }
      match(SEMICOLON);
      break;

    case RETURN:
      rule("statement","return ( expr ) ;  |  return expr ;");
      match(RETURN);
      if (lookahead == LPAREN) { match(LPAREN); Expr(); match(RPAREN); }
      else { Expr(); }
      match(SEMICOLON);
      break;

    case LBRACE:
      rule("statement","block");
      StatBlock();
      break;

    default:
      syntax_error("statement");
      while (lookahead && lookahead != SEMICOLON && lookahead != RBRACE) advance();
      if (lookahead == SEMICOLON) advance();
  }
}

/* statBlock → { { statement } } | statement | ε */
static void StatBlock(void){
  if (lookahead==LBRACE){
    rule("statBlock","{ { statement } }");
    match(LBRACE);
    while (FIRST_Statement(lookahead)) Statement();
    match(RBRACE);
  } else if (FIRST_Statement(lookahead)) {
    rule("statBlock","statement");
    Statement();
  } else {
    rule("statBlock","ε");
  }
}

/* type → integer | float | id */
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

/* fParams → id : type { [size] } { , id : type { [size] } } | ε */
static void FParams(void){
  if (lookahead==ID){
    rule("fParams","id : type { arraySize } { , id : type { arraySize } }");
    match(ID); match(COLON); Type(); while (lookahead==LBRACK) ArraySize();
    while (lookahead==COMMA){
      match(COMMA); match(ID); match(COLON); Type(); while (lookahead==LBRACK) ArraySize();
    }
  } else {
    rule("fParams","ε");
  }
}

/* aParams → expr { , expr } | ε */
static void AParams(void){
  if (lookahead==ID||lookahead==INT_LIT||lookahead==FLOAT_LIT||lookahead==LPAREN||lookahead==NOT||lookahead==PLUS||lookahead==MINUS){
    rule("aParams","expr { , expr }");
    Expr(); while (lookahead==COMMA){ match(COMMA); Expr(); }
  } else {
    rule("aParams","ε");
  }
}

/* arraySize → [ intLit ] | [ ] ;   indice → [ arithExpr ] */
static void ArraySize(void){
  rule("arraySize","[ intLit ] | [ ]");
  match(LBRACK); if (lookahead==INT_LIT) advance(); match(RBRACK);
}
static void Indice(void){
  rule("indice","[ arithExpr ]");
  match(LBRACK); ArithExpr(); match(RBRACK);
}

/* ---- expressions (LL(1), left-recursion removed) ---- */
static void Expr(void){ rule("expr","relExpr"); RelExpr(); }

static void RelExpr(void){
  rule("relExpr","arithExpr ( relOp arithExpr )?");
  ArithExpr();
  if (lookahead==LT||lookahead==LE||lookahead==GT||lookahead==GE||lookahead==EQ||lookahead==NEQ){
    advance(); ArithExpr();
  }
}

static void ArithExpr(void){
  rule("arithExpr","term { ( + | - | or ) term }");
  Term();
  while (lookahead==PLUS||lookahead==MINUS||lookahead==OR){
    advance(); Term();
  }
}

static void Term(void){
  rule("term","factor { ( * | / | and ) factor }");
  Factor();
  while (lookahead==TIMES||lookahead==DIVIDE||lookahead==AND){
    advance(); Factor();
  }
}

static void Factor(void){
  rule("factor","variable | functionCall | intLit | floatLit | ( arithExpr ) | not factor | sign factor");
  if (lookahead==NOT){ match(NOT); Factor(); }
  else if (lookahead==PLUS||lookahead==MINUS){ advance(); Factor(); }
  else if (lookahead==INT_LIT||lookahead==FLOAT_LIT){ advance(); }
  else if (lookahead==LPAREN){ match(LPAREN); ArithExpr(); match(RPAREN); }
  else if (lookahead==ID){
    match(ID);
    if (lookahead==LPAREN){ match(LPAREN); AParams(); match(RPAREN); }
    else { while (lookahead==LBRACK) Indice(); }
  } else { syntax_error("factor"); advance(); }
}

/* ---- main ---- */
int main(void){
  dfile = fopen("derivation.txt","w");
  if(!dfile){ perror("derivation.txt"); return 2; }

  int rc = parse();

  fclose(dfile);
  if (error_count==0) { fprintf(stderr, "Accepted.\n"); return rc; }
  fprintf(stderr, "Rejected with %d error(s).\n", error_count);
  return 1;
}