#ifndef syntax_h
#define syntax_h
#include "lexer.h"
#include "intern.h"
#include "scope.h"
#include <stdbool.h>
typedef struct expr expr_t;


struct expr {
  enum {
    EXPR_CALL,
    EXPR_VAR,
    EXPR_PAT_IDENT,
    EXPR_CONSTRUCTOR,
    EXPR_INT_LIT,
    EXPR_LET_BINDING,
    EXPR_STRING_LIT,
    EXPR_LAMBDA,
    EXPR_WEAKENING,
    EXPR_ALT,
  } tag;
  source_t *source;
  pos_t pos;
  union {
    struct {
      expr_t *callee;
      expr_t *argument;
    } call;
    struct {
      expr_t *try;
      expr_t *orelse;
    } alt;
    struct {
      expr_t *pattern;
      expr_t *expr;
      expr_t *in;
    } let_binding;
    de_bruijn_t var;
    intern_t ident;
    intern_t constructor;
    long int_lit;
    char *string_lit;
    struct {
      expr_t *pattern;
      expr_t *body;   
    } lambda;
    struct {
      de_bruijn_t *keep;
      size_t keep_len;
      expr_t *pattern;
      expr_t *body;   
    } weakening;
  } as;
};

expr_t *syntax_parse_expr(lexer_t *lexer, intern_table_t *table);
void syntax_expr_free(expr_t *it);

size_t syntax_scope_check_pattern(expr_t *it, scope_t *scope);
bool syntax_scope_check_expr(expr_t *it, scope_t *scope);

void syntax_dump_expr(expr_t *it);
#endif