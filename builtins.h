#ifndef BUILTINS_H
#define BUILTINS_H

#include "intern.h"
typedef struct value value_t;
typedef struct gc gc_t;
typedef value_t *builtin_func_t(gc_t *, value_t **args, size_t num_args);

typedef struct builtins builtins_t;

builtins_t *builtins_alloc(void);

builtins_t *builtins_add(builtins_t *, intern_t name, builtin_func_t *func);

builtin_func_t *builtins_lookup(builtins_t *, intern_t);

void builtins_free(builtins_t *);


#endif