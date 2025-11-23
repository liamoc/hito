#include "bitset.h"
#include "builtins.h"
#include "error.h"
#include "eval.h"
#include "intern.h"
#include "lexer.h"
#include "scope.h"
#include "source.h"
#include "stdio.h"
#include "syntax.h"
#include "error.h"
#include "value.h"

value_t *test(gc_t *gc, value_t **args, size_t num_args) {
  if (num_args != 2 || args[0]->tag != VALUE_INT || args[1]->tag != VALUE_INT)
    return NULL;
  long result = args[0]->as.integer + args[1]->as.integer;
  value_t *ret = value_alloc(gc);
  ret->tag = VALUE_INT;
  ret->as.integer = result;
  return ret;
}
int main(int argc, char**argv) {
  source_t *source = source_alloc_from_file("test.hito");
  lexer_t *lexer = lexer_alloc(source);
  token_t tok;
  intern_table_t *table = intern_table_alloc();
  builtins_t *builtins = builtins_alloc();
  builtins_add(builtins, intern(table,"prim_test"),test);
  expr_t *expr = syntax_parse_expr(lexer, builtins, table);
  printf("%p\n", expr);
  if (expr == NULL) return 1;
  syntax_dump_expr(expr);
  printf("\n");
  gc_t *gc = gc_alloc();
  value_t *v = eval(expr, gc);
  value_debug_dump(v);
  printf("\n");
}