#ifndef lexer_h
#define lexer_h

#include "source.h"

typedef enum {
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_STRING_LIT,
  TOKEN_INT_LIT,
  TOKEN_FLOAT_LIT,
  TOKEN_LBRACE,
  TOKEN_RBRACE,
  TOKEN_IDENT,
  TOKEN_CONSTRUCTOR,
  TOKEN_ASSIGN,
  TOKEN_IF,
  TOKEN_AND,
  TOKEN_OR,
  TOKEN_NOT,
  TOKEN_EQ,
  TOKEN_NOTEQ,
  TOKEN_LESS,
  TOKEN_GREATER,
  TOKEN_LESSEQ,
  TOKEN_GREATEREQ,
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_MULT,
  TOKEN_MOD,
  TOKEN_DIV,
  TOKEN_IDIV,
  TOKEN_EXP,
  TOKEN_SEMI,
  TOKEN_COMMA,
  TOKEN_PIPE,
  TOKEN_COLON,
  TOKEN_UNRECOGNISED,
  TOKEN_EOF
} token_type;
typedef struct {
  token_type type;
  pos_t pos;
  const char* start;
  size_t len;  
} token_t;

typedef struct lexer lexer_t;
// does not take ownership of the source_t
lexer_t* lexer_alloc(source_t *source_code);
source_t* lexer_source(lexer_t *lexer);
pos_t lexer_cur_pos(lexer_t* lexer);
token_t lexer_lex(lexer_t* lexer);
token_t lexer_peek(lexer_t* lexer);
void lexer_dealloc(lexer_t* lexer);

const char* lexer_token_type_to_string(token_t to_print);
#endif