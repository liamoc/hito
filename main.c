#include "error.h"
#include "intern.h"
#include "lexer.h"
#include "scope.h"
#include "source.h"
#include "stdio.h"
#include "syntax.h"
#include "error.h"
int main(int argc, char**argv) {
  source_t *source = source_alloc_from_file("test.hito");
  lexer_t *lexer = lexer_alloc(source);
  token_t tok;
  intern_table_t *table = intern_table_alloc();
  expr_t *expr = syntax_parse_expr(lexer, table);
  printf("%p\n", expr);
  if (expr == NULL) return 1;
  syntax_dump_expr(expr);
  printf("\n");
  scope_t *scope = scope_alloc();
  syntax_scope_check_expr(expr, scope);
  syntax_dump_expr(expr);
  printf("\n");
}