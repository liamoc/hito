#include "lexer.h"
#include "source.h"
#include "error.h"
#include "util.h"
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
struct lexer {
  source_t* source;
  pos_t cur_pos;
};

lexer_t* lexer_alloc(source_t *source) {
  lexer_t *it = malloc(sizeof (struct lexer));
  if (it == NULL) {
    die("out of memory: lexer allocation failed");
  }
  it->source = source;
  it->cur_pos.line = 0;
  it->cur_pos.col = 0;
  it->cur_pos.idx = 0;
  return it;
}
pos_t lexer_cur_pos(lexer_t* lexer) {
  return lexer->cur_pos;
}
source_t* lexer_source(lexer_t *lexer) {
  return lexer->source;
}
token_t lexer_lex(lexer_t* lexer) {
  const char* current;
  start: current = source_contents_from(lexer->source, lexer->cur_pos);
  if (*current == '\0') {
    token_t tok;
    tok.len = 0;
    tok.start = current;
    tok.type = TOKEN_EOF;
    return tok;
  }
  if (starts_with_any(current, " ","\t","\n","\r")) {
    lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);      
    goto start;
  }
  if (starts_with_any(current,"//")) {
    while (*current != '\n') {
      current++;
      lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
    }
    goto start;
  }
  
  token_t tok;
  tok.len = 1;
  tok.start = current;
  tok.pos = lexer->cur_pos;
  lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
  switch (*current) {
    case '(': tok.type = TOKEN_LPAREN; return tok;
    case ')': tok.type = TOKEN_RPAREN; return tok;
    case ':': if (*(current+1) == '=') {
      tok.type = TOKEN_ASSIGN; 
      tok.len = 2;
      lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
      return tok;
    } else {
      tok.type = TOKEN_COLON; 
      return tok;
    }
    case ',': tok.type = TOKEN_COMMA; return tok;
    case ';': tok.type = TOKEN_SEMI; return tok;
    case '.': if (isalnum(*(current+1))) {
      current++;
      while (isalnum(*current)) {
        tok.len++;
        current++;
        lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
      }
      tok.type = TOKEN_CONSTRUCTOR;
      return tok;
    } else break;
    case '\"': {          
      current++;
      bool escaped = false;
      while (*current != '\"' || escaped) {
        if (*current == '\0') {
          tok.type = TOKEN_UNRECOGNISED;
          error_report(
            error(ERROR_UNTERMINATED_STRING_LITERAL,lexer->source,tok.pos,1)
          );
          return tok;
        } 
        escaped = false;
        if (*current == '\\') escaped = true;
        current++; tok.len++;
        lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
      }
      current++; tok.len++;
      lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
      tok.type = TOKEN_STRING_LIT;
      return tok;
    }
  }
  if (isdigit(*current)) {
    current++;
    while (isdigit(*current)) {
      current++; tok.len++;
      lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
    }
    tok.type = TOKEN_INT_LIT;
    return tok;
  } else if (isalpha(*current)) {
    current++;
    while (isalnum(*current)) {
      current++; tok.len++;
      lexer->cur_pos = source_next_pos(lexer->source, lexer->cur_pos);
    }
    tok.type = TOKEN_IDENT;
    return tok;
  }
  
  tok.type = TOKEN_UNRECOGNISED;
  error_report(
    error(ERROR_UNRECOGNISED_TOKEN,lexer->source,tok.pos,1)
  );
  return tok;
}
  

token_t lexer_peek(lexer_t* lexer) {
  pos_t pos = lexer->cur_pos;
  token_t tok = lexer_lex(lexer);
  lexer->cur_pos = pos;
  return tok;
}
void lexer_dealloc(lexer_t* lexer) {
  free(lexer);
}

#define enum_case_str(n) case n: return #n
const char* lexer_token_type_to_string(token_t to_print) {
  switch (to_print.type) {
    enum_case_str(TOKEN_LPAREN);
    enum_case_str(TOKEN_RPAREN);
    enum_case_str(TOKEN_STRING_LIT);
    enum_case_str(TOKEN_INT_LIT);
    enum_case_str(TOKEN_IDENT);
    enum_case_str(TOKEN_ASSIGN);
    enum_case_str(TOKEN_SEMI);
    enum_case_str(TOKEN_COMMA);
    enum_case_str(TOKEN_COLON);
    enum_case_str(TOKEN_CONSTRUCTOR);
    enum_case_str(TOKEN_UNRECOGNISED);
    enum_case_str(TOKEN_EOF);
  }
}