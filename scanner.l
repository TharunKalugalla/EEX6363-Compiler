%option noyywrap yylineno nodefault
%x C_COMMENT

%{
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"
int yycolumn    = 1;
int yycol_start = 1;
%}

%%

(\r\n)                { yylineno++; yycolumn = 1; }
\r                    { yylineno++; yycolumn = 1; }
\n                    { yylineno++; yycolumn = 1; }
[ \f]+                { yycolumn += yyleng; }
\t+                   { for (int i=0; i<(int)yyleng; ++i) yycolumn += 8 - ((yycolumn-1)%8); }

"//".*                { yycolumn += yyleng; }

"/*"                  { yycolumn += yyleng; BEGIN(C_COMMENT); }
<C_COMMENT>"*/"       { yycolumn += yyleng; BEGIN(INITIAL); }
<C_COMMENT>(\r\n)     { yylineno++; yycolumn = 1; }
<C_COMMENT>\r         { yylineno++; yycolumn = 1; }
<C_COMMENT>\n         { yylineno++; yycolumn = 1; }
<C_COMMENT>[^*\r\n]+  { yycolumn += yyleng; }
<C_COMMENT>"*"[^/\r\n]* { yycolumn += yyleng; }

"class"               { yycol_start = yycolumn; yycolumn += yyleng; return CLASS; }
"implement"           { yycol_start = yycolumn; yycolumn += yyleng; return IMPLEMENT; }
"func"                { yycol_start = yycolumn; yycolumn += yyleng; return FUNC; }
"constructor"         { yycol_start = yycolumn; yycolumn += yyleng; return CONSTRUCTOR; }
"attribute"           { yycol_start = yycolumn; yycolumn += yyleng; return ATTRIBUTE; }
"public"              { yycol_start = yycolumn; yycolumn += yyleng; return PUBLIC; }
"private"             { yycol_start = yycolumn; yycolumn += yyleng; return PRIVATE; }
"local"               { yycol_start = yycolumn; yycolumn += yyleng; return LOCAL; }

"integer"             { yycol_start = yycolumn; yycolumn += yyleng; return INTEGER_TYPE; }
"float"               { yycol_start = yycolumn; yycolumn += yyleng; return FLOAT_TYPE; }
"void"                { yycol_start = yycolumn; yycolumn += yyleng; return VOID_TOK; }

"if"                  { yycol_start = yycolumn; yycolumn += yyleng; return IF; }
"then"                { yycol_start = yycolumn; yycolumn += yyleng; return THEN; }
"else"                { yycol_start = yycolumn; yycolumn += yyleng; return ELSE; }
"while"               { yycol_start = yycolumn; yycolumn += yyleng; return WHILE; }
"read"                { yycol_start = yycolumn; yycolumn += yyleng; return READ; }
"write"               { yycol_start = yycolumn; yycolumn += yyleng; return WRITE; }
"return"              { yycol_start = yycolumn; yycolumn += yyleng; return RETURN; }
"isa"                 { yycol_start = yycolumn; yycolumn += yyleng; return ISA; }

"or"                  { yycol_start = yycolumn; yycolumn += yyleng; return OR; }
"and"                 { yycol_start = yycolumn; yycolumn += yyleng; return AND; }
"not"                 { yycol_start = yycolumn; yycolumn += yyleng; return NOT; }

":="                  { yycol_start = yycolumn; yycolumn += yyleng; return ASSIGN; }
"=>"                  { yycol_start = yycolumn; yycolumn += yyleng; return ARROW; }
"<="                  { yycol_start = yycolumn; yycolumn += yyleng; return LE; }
">="                  { yycol_start = yycolumn; yycolumn += yyleng; return GE; }
"=="                  { yycol_start = yycolumn; yycolumn += yyleng; return EQ; }
"<>"                  { yycol_start = yycolumn; yycolumn += yyleng; return NEQ; }

"{"                   { yycol_start = yycolumn; yycolumn += yyleng; return LBRACE; }
"}"                   { yycol_start = yycolumn; yycolumn += yyleng; return RBRACE; }
"("                   { yycol_start = yycolumn; yycolumn += yyleng; return LPAREN; }
")"                   { yycol_start = yycolumn; yycolumn += yyleng; return RPAREN; }
"["                   { yycol_start = yycolumn; yycolumn += yyleng; return LBRACK; }
"]"                   { yycol_start = yycolumn; yycolumn += yyleng; return RBRACK; }
";"                   { yycol_start = yycolumn; yycolumn += yyleng; return SEMICOLON; }
","                   { yycol_start = yycolumn; yycolumn += yyleng; return COMMA; }
":"                   { yycol_start = yycolumn; yycolumn += yyleng; return COLON; }
"<"                   { yycol_start = yycolumn; yycolumn += yyleng; return LT; }
">"                   { yycol_start = yycolumn; yycolumn += yyleng; return GT; }
"+"                   { yycol_start = yycolumn; yycolumn += yyleng; return PLUS; }
"-"                   { yycol_start = yycolumn; yycolumn += yyleng; return MINUS; }
"*"                   { yycol_start = yycolumn; yycolumn += yyleng; return TIMES; }
"/"                   { yycol_start = yycolumn; yycolumn += yyleng; return DIVIDE; }

([0-9]+\.[0-9]*|[0-9]*\.[0-9]+)([eE][+\-]?[0-9]+)? {
  yycol_start = yycolumn; yycolumn += yyleng;
  yylval.str = strdup(yytext); return FLOAT_LIT;
}
[0-9]+([eE][+\-]?[0-9]+) {
  yycol_start = yycolumn; yycolumn += yyleng;
  yylval.str = strdup(yytext); return FLOAT_LIT;
}
0|[1-9][0-9]* {
  yycol_start = yycolumn; yycolumn += yyleng;
  yylval.str = strdup(yytext); return INT_LIT;
}

[A-Za-z_][A-Za-z0-9_]* {
  yycol_start = yycolumn; yycolumn += yyleng;
  yylval.str = strdup(yytext); return ID;
}

. {
  yycol_start = yycolumn; yycolumn += yyleng;
}

%%