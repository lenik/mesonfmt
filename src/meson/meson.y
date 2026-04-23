%{
#include <string>
#include "meson/parser_internal.hpp"

typedef void *yyscan_t;

static std::string *sdup(const char *s) { return new std::string(s); }
static std::string *sjoin3(std::string *a, const char *mid, std::string *b) {
    auto out = new std::string(*a + mid + *b);
    delete a;
    delete b;
    return out;
}
static std::string *swrap3(const char *l, std::string *m, const char *r) {
    auto out = new std::string(std::string(l) + *m + r);
    delete m;
    return out;
}
%}

%code requires {
#include <string>
#include "meson/parser_internal.hpp"
typedef void *yyscan_t;
}
%code provides {
int meson_yylex(MESON_YYSTYPE *yylval, MESON_YYLTYPE *yylloc, yyscan_t scanner, meson::ParseContext *ctx);
void meson_yyerror(MESON_YYLTYPE *loc, yyscan_t scanner, meson::ParseContext *ctx, const char *msg);
}

%define api.pure full
%define api.prefix {meson_yy}
%define parse.error verbose
%debug
%locations
%defines

%parse-param {yyscan_t scanner}
%parse-param {meson::ParseContext *ctx}
%lex-param {yyscan_t scanner}
%lex-param {meson::ParseContext *ctx}

%union {
    std::string *str;
    meson::Statement *stmt;
    meson::CallArgs *callargs;
    meson::KeywordArg *kwarg;
}

%token <str> IDENTIFIER DECIMAL_NUMBER OCTAL_NUMBER HEX_NUMBER BINARY_NUMBER STRING_LITERAL
%token NEWLINE
%token IF ELIF ELSE ENDIF FOREACH ENDFOREACH BREAK CONTINUE
%token TRUE FALSE
%token AND OR NOT IN
%token PLUS MINUS STAR SLASH PERCENT
%token EQ NE LT GT LE GE
%token ASSIGN PLUS_ASSIGN
%token LPAREN RPAREN LBRACKET RBRACKET LBRACE RBRACE COMMA COLON DOT QUESTION
%token END 0

%type <str> expression assignment_expression conditional_expression logical_or_expression logical_and_expression
%type <str> equality_expression relational_expression additive_expression multiplicative_expression unary_expression
%type <str> postfix_expression primary_expression literal integer_literal decimal_literal octal_literal hex_literal
%type <str> binary_literal string_literal boolean_literal id_expression
%type <str> function_expression method_expression subscript_expression
%type <str> expression_list
%type <callargs> argument_list positional_arguments keyword_arguments
%type <kwarg> keyword_item
%type <str> array_literal dictionary_literal key_value_list key_value_item
%type <str> condition identifier_list
%type <stmt> statement assignment_statement expression_statement selection_statement iteration_statement jump_statement
%type <stmt> simple_statement

%start build_definition

%%
build_definition:
    build_items END
  | build_items statement END {
        meson::append_statement(ctx, std::unique_ptr<meson::Statement>($2));
    }
;

build_items:
    /* empty */
  | build_items NEWLINE
  | build_items statement NEWLINE {
        meson::append_statement(ctx, std::unique_ptr<meson::Statement>($2));
    }
;

statement:
    expression_statement { $$ = $1; }
  | selection_statement { $$ = $1; }
  | iteration_statement { $$ = $1; }
  | assignment_statement { $$ = $1; }
  | jump_statement { $$ = $1; }
;

simple_statement:
    expression_statement { $$ = $1; }
  | assignment_statement { $$ = $1; }
  | jump_statement { $$ = $1; }
;

assignment_statement:
    expression ASSIGN expression {
        auto raw = *$1 + " = " + *$3;
        $$ = meson::make_statement_from_text(ctx, raw, @1.first_line, @1.first_column, @3.last_line, @3.last_column).release();
        delete $1; delete $3;
    }
  | expression PLUS_ASSIGN expression {
        auto raw = *$1 + " += " + *$3;
        $$ = meson::make_statement_from_text(ctx, raw, @1.first_line, @1.first_column, @3.last_line, @3.last_column).release();
        delete $1; delete $3;
    }
;

expression_statement:
    expression {
        $$ = meson::make_statement_from_text(ctx, *$1, @1.first_line, @1.first_column, @1.last_line, @1.last_column).release();
        delete $1;
    }
;

selection_statement:
    IF condition NEWLINE stmt_or_nls elif_parts else_part_opt ENDIF {
        $$ = meson::make_statement_from_text(ctx, "if " + *$2, @1.first_line, @1.first_column, @7.last_line, @7.last_column).release();
        delete $2;
    }
;

elif_parts:
    /* empty */
  | elif_parts ELIF condition NEWLINE stmt_or_nls { delete $3; }
;

else_part_opt:
    /* empty */
  | ELSE NEWLINE stmt_or_nls
;

iteration_statement:
    FOREACH identifier_list COLON expression NEWLINE stmt_or_nls ENDFOREACH {
        $$ = meson::make_statement_from_text(
            ctx,
            "foreach " + *$2 + " : " + *$4, @1.first_line, @1.first_column, @7.last_line, @7.last_column
        ).release();
        delete $2; delete $4;
    }
;

jump_statement:
    BREAK {
        $$ = meson::make_statement_from_text(ctx, "break", @1.first_line, @1.first_column, @1.last_line, @1.last_column).release();
    }
  | CONTINUE {
        $$ = meson::make_statement_from_text(ctx, "continue", @1.first_line, @1.first_column, @1.last_line, @1.last_column).release();
    }
;

stmt_or_nls:
    /* empty */
  | stmt_or_nls NEWLINE
  | stmt_or_nls simple_statement NEWLINE { delete $2; }
  | stmt_or_nls selection_statement NEWLINE { delete $2; }
  | stmt_or_nls iteration_statement NEWLINE { delete $2; }
;

condition:
    expression { $$ = $1; }
;

expression:
    conditional_expression { $$ = $1; }
;

conditional_expression:
    logical_or_expression { $$ = $1; }
  | logical_or_expression QUESTION expression COLON assignment_expression {
        $$ = sjoin3(sjoin3($1, " ? ", $3), " : ", $5);
    }
;

assignment_expression:
    expression { $$ = $1; }
;

logical_or_expression:
    logical_and_expression { $$ = $1; }
  | logical_or_expression OR logical_and_expression { $$ = sjoin3($1, " or ", $3); }
;

logical_and_expression:
    equality_expression { $$ = $1; }
  | logical_and_expression AND equality_expression { $$ = sjoin3($1, " and ", $3); }
;

equality_expression:
    relational_expression { $$ = $1; }
  | equality_expression EQ relational_expression { $$ = sjoin3($1, " == ", $3); }
  | equality_expression NE relational_expression { $$ = sjoin3($1, " != ", $3); }
;

relational_expression:
    additive_expression { $$ = $1; }
  | relational_expression GT additive_expression { $$ = sjoin3($1, " > ", $3); }
  | relational_expression LT additive_expression { $$ = sjoin3($1, " < ", $3); }
  | relational_expression GE additive_expression { $$ = sjoin3($1, " >= ", $3); }
  | relational_expression LE additive_expression { $$ = sjoin3($1, " <= ", $3); }
  | relational_expression IN additive_expression { $$ = sjoin3($1, " in ", $3); }
  | relational_expression NOT IN additive_expression { $$ = sjoin3($1, " not in ", $4); }
;

additive_expression:
    multiplicative_expression { $$ = $1; }
  | additive_expression PLUS multiplicative_expression { $$ = sjoin3($1, " + ", $3); }
  | additive_expression MINUS multiplicative_expression { $$ = sjoin3($1, " - ", $3); }
;

multiplicative_expression:
    unary_expression { $$ = $1; }
  | multiplicative_expression STAR unary_expression { $$ = sjoin3($1, " * ", $3); }
  | multiplicative_expression SLASH unary_expression { $$ = sjoin3($1, " / ", $3); }
  | multiplicative_expression PERCENT unary_expression { $$ = sjoin3($1, " % ", $3); }
;

unary_expression:
    postfix_expression { $$ = $1; }
  | NOT unary_expression { $$ = swrap3("not ", $2, ""); }
  | MINUS unary_expression { $$ = swrap3("-", $2, ""); }
;

primary_expression:
    literal { $$ = $1; }
  | LPAREN expression RPAREN { $$ = swrap3("(", $2, ")"); }
  | id_expression { $$ = $1; }
;

postfix_expression:
    primary_expression { $$ = $1; }
  | function_expression { $$ = $1; }
  | method_expression { $$ = $1; }
  | subscript_expression { $$ = $1; }
;

function_expression:
    postfix_expression LPAREN RPAREN { $$ = sjoin3($1, "", sdup("()")); }
  | postfix_expression LPAREN argument_list RPAREN {
        auto rendered = meson::render_call_args(*$3);
        auto args_text = new std::string(rendered);
        $$ = sjoin3(sjoin3($1, "(", args_text), "", sdup(")"));
        meson::remember_call_args(ctx, *$$, *$3);
        delete $3;
    }
;

method_expression:
    postfix_expression DOT id_expression LPAREN RPAREN { $$ = sjoin3(sjoin3($1, ".", $3), "", sdup("()")); }
  | postfix_expression DOT id_expression LPAREN argument_list RPAREN {
        auto rendered = meson::render_call_args(*$5);
        auto args_text = new std::string(rendered);
        $$ = sjoin3(sjoin3(sjoin3($1, ".", $3), "(", args_text), "", sdup(")"));
        meson::remember_call_args(ctx, *$$, *$5);
        delete $5;
    }
;

subscript_expression:
    postfix_expression LBRACKET expression RBRACKET { $$ = sjoin3(swrap3("", $1, "["), "", swrap3("", $3, "]")); }
;

argument_list:
    positional_arguments { $$ = $1; }
  | keyword_arguments { $$ = $1; }
  | positional_arguments COMMA keyword_arguments {
        for (const auto &k : $3->keyword) {
            $1->keyword.push_back(k);
        }
        delete $3;
        $$ = $1;
    }
;

positional_arguments:
    expression {
        auto out = new meson::CallArgs();
        out->positional.push_back(*$1);
        delete $1;
        $$ = out;
    }
  | positional_arguments COMMA expression {
        $1->positional.push_back(*$3);
        delete $3;
        $$ = $1;
    }
  | positional_arguments COMMA { $$ = $1; }
;

keyword_arguments:
    keyword_item {
        auto out = new meson::CallArgs();
        out->keyword.push_back(*$1);
        delete $1;
        $$ = out;
    }
  | keyword_arguments COMMA keyword_item {
        $1->keyword.push_back(*$3);
        delete $3;
        $$ = $1;
    }
  | keyword_arguments COMMA { $$ = $1; }
;

keyword_item:
    id_expression COLON expression {
        auto kw = new meson::KeywordArg();
        kw->key = *$1;
        kw->value = *$3;
        delete $1;
        delete $3;
        $$ = kw;
    }
;

expression_list:
    expression { $$ = $1; }
  | expression_list COMMA expression { $$ = sjoin3($1, ", ", $3); }
  | expression_list COMMA { $$ = $1; }
;

array_literal:
    LBRACKET RBRACKET { $$ = sdup("[]"); }
  | LBRACKET expression_list RBRACKET { $$ = swrap3("[", $2, "]"); }
;

dictionary_literal:
    LBRACE RBRACE { $$ = sdup("{}"); }
  | LBRACE key_value_list RBRACE { $$ = swrap3("{", $2, "}"); }
;

key_value_list:
    key_value_item { $$ = $1; }
  | key_value_list COMMA key_value_item { $$ = sjoin3($1, ", ", $3); }
  | key_value_list COMMA { $$ = $1; }
;

key_value_item:
    expression COLON expression { $$ = sjoin3($1, ": ", $3); }
;

literal:
    integer_literal { $$ = $1; }
  | string_literal { $$ = $1; }
  | boolean_literal { $$ = $1; }
  | array_literal { $$ = $1; }
  | dictionary_literal { $$ = $1; }
;

integer_literal:
    decimal_literal { $$ = $1; }
  | octal_literal { $$ = $1; }
  | hex_literal { $$ = $1; }
  | binary_literal { $$ = $1; }
;

decimal_literal:
    DECIMAL_NUMBER { $$ = $1; }
;

octal_literal:
    OCTAL_NUMBER { $$ = swrap3("0o", $1, ""); }
;

hex_literal:
    HEX_NUMBER { $$ = swrap3("0x", $1, ""); }
;

binary_literal:
    BINARY_NUMBER { $$ = swrap3("0b", $1, ""); }
;

string_literal:
    STRING_LITERAL { $$ = $1; }
;

boolean_literal:
    TRUE { $$ = sdup("true"); }
  | FALSE { $$ = sdup("false"); }
;

id_expression:
    IDENTIFIER { $$ = $1; }
;

identifier_list:
    id_expression { $$ = $1; }
  | identifier_list COMMA id_expression { $$ = sjoin3($1, ", ", $3); }
;
%%

void meson_yyerror(YYLTYPE *loc, yyscan_t, meson::ParseContext *ctx, const char *msg) {
    meson::add_error(ctx, loc ? loc->first_line : 1, loc ? loc->first_column : 1, msg);
}
