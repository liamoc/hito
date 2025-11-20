#include "syntax.h"
#include "error.h"
#include "lexer.h"
#include "scope.h"
#include "util.h"
#include "intern.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>

static bool _expect(lexer_t *lexer, token_type expected, error_tag on_failure) {
  token_t tok = lexer_lex(lexer);
  if (tok.type != expected) {
    error_report(error(on_failure,lexer_source(lexer),tok.pos,tok.len));
    return false;
  } else {
    return true;
  }
}
static expr_t *_alloc_expr(void) {
  expr_t *ptr = malloc(sizeof(struct expr));
  if (ptr == NULL) {
    die("Out of memory: cannot allocate expr struct");
  }
  return ptr;
}

char *syntax_parse_string_literal(const char *input) {
    if (!input || *input != '"') {
      die("Provided string is not a string literal");
    }
    const char *p = input + 1; // skip opening quote
    size_t capacity = 16;
    size_t length = 0;
    char *result = malloc(capacity);
    if (result == NULL) {
      die("Cannot allocate space for string literal");
    }

    while (*p != '\0' && *p != '"') {
        char c = *p++;
        if (c == '\\') {
            if (!*p) break; // unterminated escape
            char esc = *p++;
            switch (esc) {
                case 'n': c = '\n'; break;
                case 't': c = '\t'; break;
                case 'r': c = '\r'; break;
                case '\\': c = '\\'; break;
                case '"': c = '"'; break;
                case '\'': c = '\''; break;
                default: c = esc; break;
            }
        }
        if (length + 1 >= capacity) {
            capacity *= 2;
            char *tmp = realloc(result, capacity);
            if (tmp == NULL) {
                die("Cannot enlarge space for string literal");
            }
            result = tmp;
        }
        result[length++] = c;
    }
    if (*p != '"') {
        die("The impossible happened");
    }

    result[length] = '\0'; // null-terminate
    return result;
}

expr_t *syntax_parse_atom(lexer_t *lexer, intern_table_t *table) {  
  token_t tok = lexer_peek(lexer);  
  switch (tok.type) {
    case TOKEN_LPAREN: {
      lexer_lex(lexer);
      expr_t *inner = syntax_parse_expr(lexer, table);
      if (inner == NULL)
        return NULL;
      if (!_expect(lexer,TOKEN_RPAREN,ERROR_EXPECTED_RPAREN))
        return NULL;
      return inner;
    }
    case TOKEN_IDENT: {
      lexer_lex(lexer);
      intern_t name = intern_prefix(table,tok.start,tok.len);
      expr_t *it = _alloc_expr();
      it->pos = tok.pos;
      it->source = lexer_source(lexer);
      it->tag = EXPR_PAT_IDENT;
      it->as.ident = name;
      return it;      
    }
    case TOKEN_INT_LIT: {
      lexer_lex(lexer);
      long value = strtol(tok.start, NULL, 10);
      expr_t *lit = _alloc_expr();
      lit->pos = tok.pos;
      lit->source = lexer_source(lexer);
      lit->tag = EXPR_INT_LIT;
      lit->as.int_lit = value;
      return lit;
    }
    case TOKEN_CONSTRUCTOR: {
      lexer_lex(lexer);
      intern_t name = intern_prefix(table,tok.start,tok.len);
      expr_t *it = _alloc_expr();
      it->pos = tok.pos;
      it->source = lexer_source(lexer);
      it->tag = EXPR_CONSTRUCTOR;
      it->as.ident = name;
      return it;      
    }
    case TOKEN_STRING_LIT: {
      lexer_lex(lexer);
      char* contents = syntax_parse_string_literal(tok.start);
      expr_t *lit = _alloc_expr();
      lit->pos = tok.pos;
      lit->source = lexer_source(lexer);
      lit->tag = EXPR_STRING_LIT;
      lit->as.string_lit = contents;
      return lit;
    }
    default: return NULL;
  }
}
expr_t *syntax_parse_call_expr(lexer_t *lexer, intern_table_t *table) {
  expr_t *lhs;
  expr_t *rhs;
  expr_t *in;
  lhs = syntax_parse_atom(lexer, table);
  if (lhs == NULL)
    return NULL;
  while (1) {    
    rhs = syntax_parse_atom(lexer, table);
    if (rhs == NULL) {
      return lhs;
    } else {
      in = _alloc_expr();
      in->pos = lhs->pos;
      in->source = lexer_source(lexer);
      in->tag = EXPR_CALL;
      in->as.call.callee = lhs;
      in->as.call.argument = rhs;
      lhs = in;
    }
  }
}

expr_t *syntax_parse_body_expr(lexer_t *lexer, intern_table_t *table) {
  expr_t *lhs;
  expr_t *rhs;
  expr_t *in;
  lhs = syntax_parse_call_expr(lexer, table);
  if (lhs == NULL) goto err0;
  token_t tok = lexer_peek(lexer);
  if (tok.type == TOKEN_COLON || tok.type == TOKEN_ASSIGN) {
    lexer_lex(lexer);
    pos_t pos = lexer_cur_pos(lexer);
    rhs = syntax_parse_body_expr(lexer, table);
    if (rhs == NULL) {
      error_report(error(ERROR_EXPECTED_EXPRESSION,lexer_source(lexer),pos,1));
      goto err1;
    }
    if (tok.type == TOKEN_COLON) {
      in = _alloc_expr();
      in->pos = tok.pos;
      in->source = lexer_source(lexer);
      in->tag = EXPR_LAMBDA;
      in->as.lambda.pattern = lhs;
      in->as.lambda.body = rhs;
      return in;
    } else {      
      if (!_expect(lexer,TOKEN_SEMI,ERROR_EXPECTED_SEMI)) goto err2;
      pos = lexer_cur_pos(lexer);
      in = syntax_parse_body_expr(lexer, table);
      if (in == NULL) {
        error_report(error(ERROR_EXPECTED_EXPRESSION,lexer_source(lexer),pos,1));
        goto err2;
      }
      expr_t *ret = _alloc_expr();
      ret->pos = tok.pos;
      ret->source = lexer_source(lexer);
      ret->tag = EXPR_LET_BINDING;
      ret->as.let_binding.pattern = lhs;
      ret->as.let_binding.expr = rhs;
      ret->as.let_binding.in = in;
      return ret;
    }
  } else return lhs;
  
  err2: syntax_expr_free(rhs);
  err1: syntax_expr_free(lhs);
  err0: return NULL;
}
expr_t *syntax_parse_expr(lexer_t *lexer, intern_table_t *table) {
  expr_t *lhs;
  expr_t *rhs;
  expr_t *in;
  lhs = syntax_parse_body_expr(lexer, table);
  if (lhs == NULL) goto err0;
  token_t tok = lexer_peek(lexer);
  if (tok.type == TOKEN_COMMA) {
    lexer_lex(lexer);
    pos_t pos = lexer_cur_pos(lexer);
    rhs = syntax_parse_expr(lexer,table);
    if (rhs == NULL) {
      error_report(error(ERROR_EXPECTED_EXPRESSION,lexer_source(lexer),pos,1));
      goto err1;
    }
    in = _alloc_expr();
    in->pos = tok.pos;
    in->source = lexer_source(lexer);
    in->tag = EXPR_ALT;
    in->as.alt.try = lhs;
    in->as.alt.orelse = rhs;
    return in;
  } else return lhs;
    
  err1: syntax_expr_free(lhs);
  err0: return NULL;
}
size_t syntax_scope_check_pattern(expr_t *it, scope_t *scope) {
  switch (it->tag) {
    case EXPR_ALT:
    case EXPR_LAMBDA:
    case EXPR_LET_BINDING:
    case EXPR_VAR:
      error_report(error(ERROR_INVALID_PATTERN, it->source,it->pos,1));
      return (size_t)-1;
    case EXPR_CALL: {
      if (it->as.call.callee->tag != EXPR_CALL 
        && it->as.call.callee->tag != EXPR_CONSTRUCTOR) {
        error_report(error(ERROR_INVALID_PATTERN, it->source,it->pos,1));
        return (size_t)-1;
      }
      size_t i1 = syntax_scope_check_pattern(it->as.call.callee, scope);
      if (i1 == (size_t)-1) return i1;
      size_t i2 = syntax_scope_check_pattern(it->as.call.argument,scope);
      if (i2 == (size_t)-1) return i2;
      return (i1 + i2);
    }
    case EXPR_STRING_LIT:
    case EXPR_INT_LIT:
    case EXPR_CONSTRUCTOR:
      return 0;
    case EXPR_PAT_IDENT: {
      scope_push(scope,it->as.ident);
      return 1;
    }
  }
}
bool syntax_scope_check_expr(expr_t *it, scope_t *scope) {
  switch (it->tag) {
    case EXPR_ALT:
      return syntax_scope_check_expr(it->as.alt.try, scope)
          && syntax_scope_check_expr(it->as.alt.orelse, scope);
    case EXPR_LAMBDA: {
      size_t amount = syntax_scope_check_pattern(it->as.lambda.pattern,scope);
      if (amount == (size_t)-1)
        return false;
      
      bool ret = syntax_scope_check_expr(it->as.lambda.body,scope);
      scope_pop(scope,amount);
      return ret;
    }
    case EXPR_LET_BINDING: {
      if (!syntax_scope_check_expr(it->as.let_binding.expr,scope))
        return false;
      size_t amount = syntax_scope_check_pattern(it->as.let_binding.pattern,scope);
      if (amount == (size_t)-1)
        return false;
      bool ret = syntax_scope_check_expr(it->as.let_binding.in,scope);
      scope_pop(scope,amount);
      return ret;
    } 
    case EXPR_CALL:
      return syntax_scope_check_expr(it->as.call.callee, scope)
          && syntax_scope_check_expr(it->as.call.argument, scope);
    case EXPR_STRING_LIT:
    case EXPR_INT_LIT:
    case EXPR_CONSTRUCTOR:
    case EXPR_VAR:
      return true;
    case EXPR_PAT_IDENT: {
      de_bruijn_t idx = scope_lookup(scope, it->as.ident);
      if (idx == (de_bruijn_t)-1) {
        error_report(error(ERROR_UNKNOWN_VARIABLE, it->source, it->pos, strlen(it->as.ident)));
        return false;
      }
      it->tag = EXPR_VAR;
      it->as.var = idx;
      return true;
    }
  }
}


void syntax_expr_free(expr_t *it) {
  switch (it->tag) {
    case EXPR_ALT:
      syntax_expr_free(it->as.alt.try);
      syntax_expr_free(it->as.alt.orelse);
      break;
    case EXPR_LAMBDA:
      syntax_expr_free(it->as.lambda.pattern);
      syntax_expr_free(it->as.lambda.body);
      break;
    case EXPR_LET_BINDING:
      syntax_expr_free(it->as.let_binding.expr);
      syntax_expr_free(it->as.let_binding.in);
      break;
    case EXPR_CALL:
      syntax_expr_free(it->as.call.callee);
      syntax_expr_free(it->as.call.argument);
      break;
    case EXPR_STRING_LIT:
      free(it->as.string_lit);
      break;
    default: break;
  }
  free(it);
}
void syntax_dump_expr(expr_t *it) {  
  switch (it->tag) {
    case EXPR_ALT:
      printf("alt(");
      syntax_dump_expr(it->as.alt.try);
      printf(",");
      syntax_dump_expr(it->as.alt.orelse);
      printf(")");
      break;
    case EXPR_LAMBDA:
      printf("lambda(");
      syntax_dump_expr(it->as.lambda.pattern);
      printf(",");
      syntax_dump_expr(it->as.lambda.body);
      printf(")");
      break;
    case EXPR_LET_BINDING:
      printf("let(");
      syntax_dump_expr(it->as.let_binding.pattern);
      printf(":=");
      syntax_dump_expr(it->as.let_binding.expr);
      printf(",");
      syntax_dump_expr(it->as.let_binding.in);
      printf(")");
      break;
    case EXPR_CALL:
      printf("call(");
      syntax_dump_expr(it->as.call.callee);
      printf(", ");
      syntax_dump_expr(it->as.call.argument);
      printf(")");
      break;
    case EXPR_STRING_LIT:
      printf("\"%s\"",it->as.string_lit);
      break;
    case EXPR_INT_LIT:
      printf("%ld", it->as.int_lit);
      break;
    case EXPR_PAT_IDENT:
      printf("$%s", it->as.ident);
      break;
    case EXPR_VAR:
      printf("\\%zu", it->as.var);
      break;
    case EXPR_CONSTRUCTOR:
      printf(":%s", it->as.constructor);
      break;
    default: break;
  }
}

