%{
#include <stdio.h>
#include <stdlib.h>

int yylex(void);

/* Keep yyerror simple to avoid needing YYLTYPE here */
int yyerror(const char *s) {
  fprintf(stderr, "Syntax error: %s\n", s);
  return 0;
}
%}

%define parse.error verbose
%locations

/* Use %union (do NOT also use %define api.value.type) */
%union { char *str; }

/* Tokens */
%token LPAREN RPAREN LBRACE RBRACE LBRACK RBRACK SEMICOLON COMMA DOT COLON
%token ARROW ASSIGN
%token PLUS MINUS TIMES DIVIDE
%token LT GT LE GE EQ NEQ
%token AND OR NOT
%token IF ELSE INTEGER_TYPE FLOAT_TYPE SELF ISA FUNC PRIVATE THEN PUBLIC LOCAL IMPLEMENT READ WRITE VOID_TOK RETURN WHILE CLASS ATTRIBUTE CONSTRUCTOR
%token <str> ID INT_LIT FLOAT_LIT

%%

/* Tiny driver: accept any sequence and print what we read */
program
    : /* empty */
    | program anytok
    ;

anytok
    : LPAREN     { printf("TOKEN LPAREN at %d:%d\n", @$.first_line, @$.first_column); }
    | RPAREN     { printf("TOKEN RPAREN at %d:%d\n", @$.first_line, @$.first_column); }
    | LBRACE     { printf("TOKEN LBRACE at %d:%d\n", @$.first_line, @$.first_column); }
    | RBRACE     { printf("TOKEN RBRACE at %d:%d\n", @$.first_line, @$.first_column); }
    | LBRACK     { printf("TOKEN LBRACK at %d:%d\n", @$.first_line, @$.first_column); }
    | RBRACK     { printf("TOKEN RBRACK at %d:%d\n", @$.first_line, @$.first_column); }
    | SEMICOLON  { printf("TOKEN SEMICOLON at %d:%d\n", @$.first_line, @$.first_column); }
    | COMMA      { printf("TOKEN COMMA at %d:%d\n", @$.first_line, @$.first_column); }
    | DOT        { printf("TOKEN DOT at %d:%d\n", @$.first_line, @$.first_column); }
    | COLON      { printf("TOKEN COLON at %d:%d\n", @$.first_line, @$.first_column); }
    | ARROW      { printf("TOKEN ARROW at %d:%d\n", @$.first_line, @$.first_column); }
    | ASSIGN     { printf("TOKEN ASSIGN at %d:%d\n", @$.first_line, @$.first_column); }
    | PLUS       { printf("TOKEN PLUS at %d:%d\n", @$.first_line, @$.first_column); }
    | MINUS      { printf("TOKEN MINUS at %d:%d\n", @$.first_line, @$.first_column); }
    | TIMES      { printf("TOKEN TIMES at %d:%d\n", @$.first_line, @$.first_column); }
    | DIVIDE     { printf("TOKEN DIVIDE at %d:%d\n", @$.first_line, @$.first_column); }
    | LT         { printf("TOKEN LT at %d:%d\n", @$.first_line, @$.first_column); }
    | GT         { printf("TOKEN GT at %d:%d\n", @$.first_line, @$.first_column); }
    | LE         { printf("TOKEN LE at %d:%d\n", @$.first_line, @$.first_column); }
    | GE         { printf("TOKEN GE at %d:%d\n", @$.first_line, @$.first_column); }
    | EQ         { printf("TOKEN EQ at %d:%d\n", @$.first_line, @$.first_column); }
    | NEQ        { printf("TOKEN NEQ at %d:%d\n", @$.first_line, @$.first_column); }
    | AND        { printf("TOKEN AND at %d:%d\n", @$.first_line, @$.first_column); }
    | OR         { printf("TOKEN OR at %d:%d\n", @$.first_line, @$.first_column); }
    | NOT        { printf("TOKEN NOT at %d:%d\n", @$.first_line, @$.first_column); }
    | ELSE       { printf("TOKEN ELSE at %d:%d\n", @$.first_line, @$.first_column); }
    | INTEGER_TYPE { printf("TOKEN INTEGER_TYPE at %d:%d\n", @$.first_line, @$.first_column); }
    | FLOAT_TYPE { printf("TOKEN FLOAT_TYPE at %d:%d\n", @$.first_line, @$.first_column); }
    | SELF       { printf("TOKEN SELF at %d:%d\n", @$.first_line, @$.first_column); }
    | ISA        { printf("TOKEN ISA at %d:%d\n", @$.first_line, @$.first_column); }
    | FUNC       { printf("TOKEN FUNC at %d:%d\n", @$.first_line, @$.first_column); }
    | PRIVATE    { printf("TOKEN PRIVATE at %d:%d\n", @$.first_line, @$.first_column); }
    | PUBLIC     { printf("TOKEN PUBLIC at %d:%d\n", @$.first_line, @$.first_column); }
    | THEN       { printf("TOKEN THEN at %d:%d\n", @$.first_line, @$.first_column); }
    | LOCAL      { printf("TOKEN LOCAL at %d:%d\n", @$.first_line, @$.first_column); }
    | IMPLEMENT  { printf("TOKEN IMPLEMENT at %d:%d\n", @$.first_line, @$.first_column); }
    | READ       { printf("TOKEN READ at %d:%d\n", @$.first_line, @$.first_column); }
    | WRITE      { printf("TOKEN WRITE at %d:%d\n", @$.first_line, @$.first_column); }
    | VOID_TOK   { printf("TOKEN VOID at %d:%d\n", @$.first_line, @$.first_column); }
    | RETURN     { printf("TOKEN RETURN at %d:%d\n", @$.first_line, @$.first_column); }
    | WHILE      { printf("TOKEN WHILE at %d:%d\n", @$.first_line, @$.first_column); }
    | CLASS      { printf("TOKEN CLASS at %d:%d\n", @$.first_line, @$.first_column); }
    | ATTRIBUTE  { printf("TOKEN ATTRIBUTE at %d:%d\n", @$.first_line, @$.first_column); }
    | CONSTRUCTOR{ printf("TOKEN CONSTRUCTOR at %d:%d\n", @$.first_line, @$.first_column); }
    | ID         { printf("TOKEN ID('%s') at %d:%d\n", $1, @$.first_line, @$.first_column); free($1); }
    | INT_LIT    { printf("TOKEN INT_LIT('%s') at %d:%d\n", $1, @$.first_line, @$.first_column); free($1); }
    | FLOAT_LIT  { printf("TOKEN FLOAT_LIT('%s') at %d:%d\n", $1, @$.first_line, @$.first_column); free($1); }
    ;
%%
int main(void){ return yyparse(); }