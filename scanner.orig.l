%{
#include "y.tab.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ----- Location tracking (line/column) ----- */
int curr_line = 1;
int curr_col  = 1;

/* Bison will provide yylloc when %locations is enabled */
extern YYLTYPE yylloc;

/* Symbol table: a very small linked list of unique identifiers */
typedef struct Sym {
    char *name;
    struct Sym *next;
} Sym;

static Sym *sym_head = NULL;

static int sym_exists(const char *s) {
    for (Sym *p = sym_head; p; p = p->next) {
        if (strcmp(p->name, s) == 0) return 1;
    }
    return 0;
}

static void sym_insert(const char *s) {
    if (sym_exists(s)) return;
    Sym *node = (Sym*)malloc(sizeof(Sym));
    node->name = strdup(s);
    node->next = sym_head;
    sym_head = node;
}

void print_symbol_table(void) {
    fprintf(stdout, "\n=== SYMBOL TABLE (identifiers) ===\n");
    for (Sym *p = sym_head; p; p = p->next) {
        fprintf(stdout, "%s\n", p->name);
    }
}

/* Helper to set token location spans */
static void set_loc(int length) {
    yylloc.first_line = yylloc.last_line = curr_line;
    yylloc.first_column = curr_col;
    yylloc.last_column = curr_col + length - 1;
    curr_col += length;
}

%}

%option noyywrap nodefault

%x COMMENT

/* ----- Patterns ----- */

%%

/* Newlines update line/column */
\r?\n           { curr_line++; curr_col = 1; /* not a token */ }

/* Whitespace (tabs/spaces) */
[ \t\f\r]+      { set_loc(yyleng); /* skip */ }

/* Line comments */
"//".*          { set_loc(yyleng); /* skip */ }

/* Block comments */
"/*"            { BEGIN(COMMENT); set_loc(2); }
<COMMENT>[^*\n]+ { set_loc(yyleng); }           /* consume inside */
<COMMENT>"*"+[^*/] { set_loc(yyleng); }         /* consume stars not closing */
<COMMENT>\n     { curr_line++; curr_col = 1; }   /* newline inside comment */
<COMMENT>"*/"   { BEGIN(INITIAL); set_loc(2); }
<COMMENT><<EOF>> {
    fprintf(stderr, "Lexical error: unterminated block comment at line %d, col %d\n", curr_line, curr_col);
    BEGIN(INITIAL);
}

/* ----- Multi-char operators (longest match first) ----- */
"=>"
    { set_loc(2); return ARROW; }
":="
    { set_loc(2); return ASSIGN; }
"=="
    { set_loc(2); return EQ; }
"<>"
    { set_loc(2); return NEQ; }
"<="
    { set_loc(2); return LE; }
">="
    { set_loc(2); return GE; }

/* ----- Single-char punctuation/operators ----- */
"(" { set_loc(1); return LPAREN; }
")" { set_loc(1); return RPAREN; }
"{" { set_loc(1); return LBRACE; }
"}" { set_loc(1); return RBRACE; }
"[" { set_loc(1); return LBRACK; }
"]" { set_loc(1); return RBRACK; }
";" { set_loc(1); return SEMICOLON; }
"," { set_loc(1); return COMMA; }
"." { set_loc(1); return DOT; }
":" { set_loc(1); return COLON; }

"+" { set_loc(1); return PLUS; }
"-" { set_loc(1); return MINUS; }
"*" { set_loc(1); return TIMES; }
"/" { set_loc(1); return DIVIDE; }
"<" { set_loc(1); return LT; }
">" { set_loc(1); return GT; }

/* ----- Keywords and boolean operators ----- */
"and"        { set_loc(3); return AND; }
"or"         { set_loc(2); return OR; }
"not"        { set_loc(3); return NOT; }

"else"       { set_loc(4); return ELSE; }
"integer"    { set_loc(7); return INTEGER_TYPE; }
"float"      { set_loc(5); return FLOAT_TYPE; }
"self"       { set_loc(4); return SELF; }
"isa"        { set_loc(3); return ISA; }
"func"       { set_loc(4); return FUNC; }
"private"    { set_loc(7); return PRIVATE; }
"public"     { set_loc(6); return PUBLIC; }
"then"       { set_loc(4); return THEN; }
"local"      { set_loc(5); return LOCAL; }
"implement"  { set_loc(9); return IMPLEMENT; }
"read"       { set_loc(4); return READ; }
"write"      { set_loc(5); return WRITE; }
"void"       { set_loc(4); return VOID_TOK; }
"return"     { set_loc(6); return RETURN; }
"while"      { set_loc(5); return WHILE; }
"class"      { set_loc(5); return CLASS; }
"attribute"  { set_loc(9); return ATTRIBUTE; }
/* Accept both 'constructor' (per TMA #2 grammar) and 'construct' (if appears in specs) */
"constructor" { set_loc(11); return CONSTRUCTOR; }
"construct"   { set_loc(9);  return CONSTRUCTOR; }

/* ----- Identifiers ----- */
[A-Za-z][A-Za-z0-9_]* {
    set_loc(yyleng);
    sym_insert(yytext);
    yylval.str = strdup(yytext);
    return ID;
}

/* ----- Numeric literals ----- */
/* Integer: 0 or nonzero followed by digits */
0|[1-9][0-9]* {
    set_loc(yyleng);
    yylval.str = strdup(yytext);
    return INT_LIT;
}

/* Float (simple, permissive): digits '.' digits (optional exponent), or integer '.' '0' (as per spec) */
([0-9]+\.[0-9]*[1-9]|[0-9]+\.0)([eE][+\-]?[0-9]+)? {
    set_loc(yyleng);
    yylval.str = strdup(yytext);
    return FLOAT_LIT;
}

/* ----- Anything else: error, skip one char ----- */
. {
    set_loc(1);
    fprintf(stderr, "Lexical error: unexpected character '%s' at line %d, col %d\n", yytext, yylloc.first_line, yylloc.first_column);
}

%%
