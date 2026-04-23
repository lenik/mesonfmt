%option reentrant
%option bison-bridge
%option bison-locations
%option noyywrap
%option nounput
%option noinput
%option nodefault
%option prefix="meson_yy"
%option yylineno

%{
#include <string>

#include "meson.tab.h"
#include "meson/parser_internal.hpp"

#define YYSTYPE MESON_YYSTYPE
#define YYLTYPE MESON_YYLTYPE
#define YY_DECL int meson_yylex(MESON_YYSTYPE *yylval_param, MESON_YYLTYPE *yylloc_param, yyscan_t yyscanner, meson::ParseContext *ctx)
#define YY_USER_ACTION do { \
    yylloc->first_line = yylineno; \
    yylloc->last_line = yylineno; \
    yylloc->first_column = meson_column; \
    yylloc->last_column = meson_column + yyleng - 1; \
    meson_column += yyleng; \
} while (0);

static int paren_depth = 0;
static int bracket_depth = 0;
static int brace_depth = 0;
static int meson_column = 1;
%}

%%
[ \t\r\f]+                          { /* skip */ }
\#[^\n]*                            { /* skip comment */ }

"("                                 { paren_depth++; return LPAREN; }
")"                                 { if (paren_depth > 0) paren_depth--; return RPAREN; }
"["                                 { bracket_depth++; return LBRACKET; }
"]"                                 { if (bracket_depth > 0) bracket_depth--; return RBRACKET; }
"{"                                 { brace_depth++; return LBRACE; }
"}"                                 { if (brace_depth > 0) brace_depth--; return RBRACE; }

"'''"([^\\]|\\.|\\\n)*"'''"          { yylval->str = new std::string(yytext); return STRING_LITERAL; }
\"([^\\\"\n]|\\.)*\"                { yylval->str = new std::string(yytext); return STRING_LITERAL; }
\'([^\\'\n]|\\.)*\'                 { yylval->str = new std::string(yytext); return STRING_LITERAL; }

"if"                                { if (paren_depth == 0 && bracket_depth == 0 && brace_depth == 0) return IF; yylval->str = new std::string(yytext); return IDENTIFIER; }
"elif"                              { if (paren_depth == 0 && bracket_depth == 0 && brace_depth == 0) return ELIF; yylval->str = new std::string(yytext); return IDENTIFIER; }
"else"                              { if (paren_depth == 0 && bracket_depth == 0 && brace_depth == 0) return ELSE; yylval->str = new std::string(yytext); return IDENTIFIER; }
"endif"                             { if (paren_depth == 0 && bracket_depth == 0 && brace_depth == 0) return ENDIF; yylval->str = new std::string(yytext); return IDENTIFIER; }
"foreach"                           { if (paren_depth == 0 && bracket_depth == 0 && brace_depth == 0) return FOREACH; yylval->str = new std::string(yytext); return IDENTIFIER; }
"endforeach"                        { if (paren_depth == 0 && bracket_depth == 0 && brace_depth == 0) return ENDFOREACH; yylval->str = new std::string(yytext); return IDENTIFIER; }
"break"                             { return BREAK; }
"continue"                          { return CONTINUE; }
"true"                              { return TRUE; }
"false"                             { return FALSE; }
"and"                               { return AND; }
"or"                                { return OR; }
"not"                               { return NOT; }
"in"                                { return IN; }

"\n"[ \t]*"."                       { meson_column = 2; return DOT; }
"\n"                                { meson_column = 1; if (paren_depth == 0 && bracket_depth == 0 && brace_depth == 0) return NEWLINE; }

"=="                                { return EQ; }
"!="                                { return NE; }
">="                                { return GE; }
"<="                                { return LE; }
"+="                                { return PLUS_ASSIGN; }
"="                                 { return ASSIGN; }
">"                                 { return GT; }
"<"                                 { return LT; }
"+"                                 { return PLUS; }
"-"                                 { return MINUS; }
"*"                                 { return STAR; }
"/"                                 { return SLASH; }
"%"                                 { return PERCENT; }
","                                 { return COMMA; }
":"                                 { return COLON; }
"."                                 { return DOT; }
"?"                                 { return QUESTION; }

"0b"[01]+                           { yylval->str = new std::string(yytext + 2); return BINARY_NUMBER; }
"0o"[0-7]+                          { yylval->str = new std::string(yytext + 2); return OCTAL_NUMBER; }
"0x"[a-fA-F0-9]+                    { yylval->str = new std::string(yytext + 2); return HEX_NUMBER; }
[1-9][0-9]*                         { yylval->str = new std::string(yytext); return DECIMAL_NUMBER; }
"0"                                 { yylval->str = new std::string("0"); return DECIMAL_NUMBER; }
[A-Za-z_][A-Za-z0-9_]*              { yylval->str = new std::string(yytext); return IDENTIFIER; }

.                                   { meson::add_error(ctx, yylloc->first_line, yylloc->first_column, "unexpected character"); }
%%
